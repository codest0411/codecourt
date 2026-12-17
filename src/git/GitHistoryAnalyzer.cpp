#include "codecourt/git/GitHistoryAnalyzer.hpp"

#include <git2.h>

#include <algorithm>
#include <array>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

#include "codecourt/platform/PlatformAbstraction.hpp"

namespace codecourt::git {

namespace {

struct Libgit2Session {
    Libgit2Session() { git_libgit2_init(); }
    ~Libgit2Session() { git_libgit2_shutdown(); }
};

std::string oidToHex(const git_oid* oid, std::size_t len = 40) {
    std::array<char, GIT_OID_HEXSZ + 1> buf{};
    git_oid_tostr(buf.data(), buf.size(), oid);
    std::string full(buf.data());
    if (len < full.size()) {
        return full.substr(0, len);
    }
    return full;
}

std::string epochToIso8601(git_time_t epoch) {
    const std::time_t tt = static_cast<std::time_t>(epoch);
    std::tm utc_tm{};
#ifdef _WIN32
    gmtime_s(&utc_tm, &tt);
#else
    gmtime_r(&tt, &utc_tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&utc_tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

struct DiffCollectorPayload {
    std::set<std::string> touched_files;
    std::vector<DiffHunk> hunks;
};

int onDiffFile(const git_diff_delta* delta, float /*progress*/, void* payload) {
    auto* data = static_cast<DiffCollectorPayload*>(payload);
    if (delta != nullptr && delta->new_file.path != nullptr) {
        data->touched_files.insert(
            platform::PlatformAbstraction::normalizePathString(delta->new_file.path));
    }
    return 0;
}

int onDiffHunk(const git_diff_delta* delta, const git_diff_hunk* hunk, void* payload) {
    auto* data = static_cast<DiffCollectorPayload*>(payload);
    if (delta == nullptr || hunk == nullptr || delta->new_file.path == nullptr) {
        return 0;
    }
    DiffHunk h;
    h.file = platform::PlatformAbstraction::normalizePathString(delta->new_file.path);
    h.old_start = hunk->old_start;
    h.old_lines = hunk->old_lines;
    h.new_start = hunk->new_start;
    h.new_lines = hunk->new_lines;
    h.header = std::string(hunk->header, hunk->header_len);
    while (!h.header.empty() && (h.header.back() == '\n' || h.header.back() == '\r')) {
        h.header.pop_back();
    }
    data->hunks.push_back(std::move(h));
    return 0;
}

struct TreeExportPayload {
    git_repository* repo{nullptr};
    std::filesystem::path target_root;
    bool had_error{false};
    std::string error_msg;
};

int onTreeWalk(const char* root, const git_tree_entry* entry, void* payload) {
    auto* data = static_cast<TreeExportPayload*>(payload);
    if (git_tree_entry_type(entry) != GIT_OBJECT_BLOB) {
        return 0;
    }
    const char* name = git_tree_entry_name(entry);
    std::filesystem::path rel = std::filesystem::path(root) / name;
    const auto out_path = data->target_root / rel;
    if (!platform::PlatformAbstraction::isSafeSubpath(data->target_root, out_path)) {
        data->had_error = true;
        data->error_msg = "Unsafe path in Git tree: " + rel.string();
        return -1;
    }

    git_blob* blob = nullptr;
    if (git_blob_lookup(&blob, data->repo, git_tree_entry_id(entry)) != 0) {
        data->had_error = true;
        data->error_msg = "Failed to read Git blob for " + rel.string();
        return -1;
    }

    std::error_code ec;
    std::filesystem::create_directories(out_path.parent_path(), ec);
    std::ofstream ofs(out_path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        git_blob_free(blob);
        data->had_error = true;
        data->error_msg = "Failed to write exported file: " + out_path.string();
        return -1;
    }
    const auto* raw = static_cast<const char*>(git_blob_rawcontent(blob));
    const auto size = static_cast<std::streamsize>(git_blob_rawsize(blob));
    if (size > 0) {
        ofs.write(raw, size);
    }
    git_blob_free(blob);
    return 0;
}

}  // namespace

platform::Result<GitAnalysisResult> GitHistoryAnalyzer::analyze(
    const std::filesystem::path& repo_root, const ast::SourceAnalysisResult& source_info,
    int max_commits) {
    Libgit2Session session;
    GitAnalysisResult result;

    git_repository* repo = nullptr;
    const int open_rc = git_repository_open_ext(&repo, repo_root.string().c_str(), 0, nullptr);
    if (open_rc != 0) {
        result.is_git_repo = false;
        result.diagnostic_note = "Not a Git repository (Git weight contribution set to 0).";
        return platform::Result<GitAnalysisResult>::ok(std::move(result));
    }

    result.is_git_repo = true;

    git_reference* head_ref = nullptr;
    if (git_repository_head(&head_ref, repo) == 0) {
        const char* shorthand = git_reference_shorthand(head_ref);
        if (shorthand != nullptr) {
            result.head_branch = shorthand;
        }
        const git_oid* target = git_reference_target(head_ref);
        if (target != nullptr) {
            result.head_sha = oidToHex(target);
        }
        git_reference_free(head_ref);
    }

    git_revwalk* walker = nullptr;
    if (git_revwalk_new(&walker, repo) != 0) {
        git_repository_free(repo);
        result.diagnostic_note = "Repository has no commits yet.";
        return platform::Result<GitAnalysisResult>::ok(std::move(result));
    }

    git_revwalk_sorting(walker, GIT_SORT_TOPOLOGICAL | GIT_SORT_TIME);
    if (git_revwalk_push_head(walker) != 0) {
        git_revwalk_free(walker);
        git_repository_free(repo);
        result.diagnostic_note = "HEAD has no commit history yet.";
        return platform::Result<GitAnalysisResult>::ok(std::move(result));
    }

    git_oid oid{};
    int idx = 0;
    while (idx < max_commits && git_revwalk_next(&oid, walker) == 0) {
        git_commit* commit = nullptr;
        if (git_commit_lookup(&commit, repo, &oid) != 0) {
            continue;
        }

        CommitRecord rec;
        rec.sha = oidToHex(&oid, 40);
        rec.short_sha = oidToHex(&oid, 7);
        const char* summary = git_commit_summary(commit);
        rec.summary = summary != nullptr ? summary : "";
        const git_time_t commit_time = git_commit_time(commit);
        rec.commit_epoch = static_cast<std::int64_t>(commit_time);
        rec.timestamp_iso = epochToIso8601(commit_time);
        rec.commits_ago = idx;

        git_tree* commit_tree = nullptr;
        git_tree* parent_tree = nullptr;
        if (git_commit_tree(&commit_tree, commit) == 0) {
            if (git_commit_parentcount(commit) > 0) {
                git_commit* parent = nullptr;
                if (git_commit_parent(&parent, commit, 0) == 0) {
                    git_commit_tree(&parent_tree, parent);
                    git_commit_free(parent);
                }
            }

            git_diff* diff = nullptr;
            git_diff_options diff_opts = GIT_DIFF_OPTIONS_INIT;
            diff_opts.context_lines = 0;
            if (git_diff_tree_to_tree(&diff, repo, parent_tree, commit_tree, &diff_opts) == 0) {
                DiffCollectorPayload payload;
                git_diff_foreach(diff, &onDiffFile, nullptr, &onDiffHunk, nullptr, &payload);
                rec.touched_files.assign(payload.touched_files.begin(),
                                         payload.touched_files.end());

                for (auto& hunk : payload.hunks) {
                    std::set<std::string> matched;
                    const int hunk_end = hunk.new_start + std::max(1, hunk.new_lines) - 1;
                    for (const auto& fn : source_info.functions) {
                        if (fn.file == hunk.file &&
                            !(hunk_end < fn.start_line || hunk.new_start > fn.end_line)) {
                            matched.insert(fn.qualified_name);
                        }
                    }
                    hunk.matched_functions.assign(matched.begin(), matched.end());
                }
                rec.hunks = std::move(payload.hunks);
                git_diff_free(diff);
            }
        }

        if (parent_tree != nullptr)
            git_tree_free(parent_tree);
        if (commit_tree != nullptr)
            git_tree_free(commit_tree);
        git_commit_free(commit);

        result.commits.push_back(std::move(rec));
        ++idx;
    }

    git_revwalk_free(walker);
    git_repository_free(repo);
    return platform::Result<GitAnalysisResult>::ok(std::move(result));
}

platform::Result<std::string> GitHistoryAnalyzer::exportRevisionToWorkspace(
    const std::filesystem::path& repo_root, std::string_view revision_spec,
    const std::filesystem::path& target_workspace) {
    Libgit2Session session;

    git_repository* repo = nullptr;
    if (git_repository_open_ext(&repo, repo_root.string().c_str(), 0, nullptr) != 0) {
        return platform::Result<std::string>::err(
            platform::DiagnosticError{platform::ErrorCode::GIT_ERROR, "git",
                                      "Cannot open Git repository at: " + repo_root.string(),
                                      "Verify the project contains a .git directory."});
    }

    git_object* obj = nullptr;
    const std::string rev(revision_spec);
    if (git_revparse_single(&obj, repo, rev.c_str()) != 0) {
        git_repository_free(repo);
        return platform::Result<std::string>::err(platform::DiagnosticError{
            platform::ErrorCode::GIT_ERROR, "git", "Failed to resolve Git revision: '" + rev + "'",
            "Verify the commit SHA, tag, or HEAD~N expression exists."});
    }

    const std::string resolved_sha = oidToHex(git_object_id(obj), 40);

    git_object* tree_obj = nullptr;
    if (git_object_peel(&tree_obj, obj, GIT_OBJECT_TREE) != 0) {
        git_object_free(obj);
        git_repository_free(repo);
        return platform::Result<std::string>::err(
            platform::DiagnosticError{platform::ErrorCode::GIT_ERROR, "git",
                                      "Revision '" + rev + "' does not resolve to a tree.",
                                      "Pass a commit or tag revision."});
    }

    auto* tree = reinterpret_cast<git_tree*>(tree_obj);
    TreeExportPayload payload{repo, target_workspace, false, ""};
    const int walk_rc = git_tree_walk(tree, GIT_TREEWALK_PRE, &onTreeWalk, &payload);

    git_object_free(tree_obj);
    git_object_free(obj);
    git_repository_free(repo);

    if (walk_rc != 0 || payload.had_error) {
        return platform::Result<std::string>::err(platform::DiagnosticError{
            platform::ErrorCode::GIT_ERROR, "git",
            payload.error_msg.empty() ? "Failed to export Git tree snapshot." : payload.error_msg,
            "Verify disk permissions and repository integrity."});
    }

    return platform::Result<std::string>::ok(resolved_sha);
}

}  // namespace codecourt::git
