#include <git2.h>

#include <catch2/catch_test_macros.hpp>

#include "codecourt/core/Engine.hpp"
#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/reports/ReportGenerator.hpp"
#include "codecourt/storage/AtomicFile.hpp"

using namespace codecourt;

namespace {

void commitAllFiles(const std::filesystem::path& repo_root, const std::string& message) {
    git_libgit2_init();
    git_repository* repo = nullptr;
    if (git_repository_open(&repo, repo_root.string().c_str()) != 0) {
        REQUIRE(git_repository_init(&repo, repo_root.string().c_str(), 0) == 0);
    }

    git_index* index = nullptr;
    REQUIRE(git_repository_index(&index, repo) == 0);
    REQUIRE(git_index_add_all(index, nullptr, 0, nullptr, nullptr) == 0);
    REQUIRE(git_index_write(index) == 0);

    git_oid tree_oid{};
    REQUIRE(git_index_write_tree(&tree_oid, index) == 0);
    git_tree* tree = nullptr;
    REQUIRE(git_tree_lookup(&tree, repo, &tree_oid) == 0);

    git_signature* sig = nullptr;
    REQUIRE(git_signature_now(&sig, "CodeCourt Test", "test@codecourt.local") == 0);

    git_oid parent_oid{};
    git_commit* parent_commit = nullptr;
    const git_commit* parents[1]{nullptr};
    std::size_t parent_count = 0;
    if (git_reference_name_to_id(&parent_oid, repo, "HEAD") == 0 &&
        git_commit_lookup(&parent_commit, repo, &parent_oid) == 0) {
        parents[0] = parent_commit;
        parent_count = 1;
    }

    git_oid commit_oid{};
    REQUIRE(git_commit_create(&commit_oid, repo, "HEAD", sig, sig, nullptr, message.c_str(), tree,
                              parent_count, parents) == 0);

    if (parent_commit != nullptr)
        git_commit_free(parent_commit);
    git_signature_free(sig);
    git_tree_free(tree);
    git_index_free(index);
    git_repository_free(repo);
    git_libgit2_shutdown();
}

}  // namespace

TEST_CASE("End-to-end import, ranking, Parallel Jury, and Markdown/HTML/JSON reports",
          "[integration][pipeline]") {
    auto ws_res = platform::PlatformAbstraction::createIsolatedWorkspace("codecourt-e2e-");
    REQUIRE(ws_res.hasValue());
    const auto repo_root = ws_res.value().path();

    // Commit 1: clean calculator implementation (includes one-line helper to verify scope
    // tracking).
    REQUIRE(storage::AtomicFile::writeText(
                repo_root / "src" / "calculator.cpp",
                "double roundHalfUp(double v) { return v; }\n"
                "double applyDiscount(double price, int percent) {\n"
                "    return roundHalfUp(price * (1.0 - (static_cast<double>(percent) / 100.0)));\n"
                "}\n")
                .hasValue());
    REQUIRE(storage::AtomicFile::writeText(repo_root / "tests" / "test_calc.cpp",
                                           "TEST_CASE(\"Discount calculation\", \"[calc]\") {\n"
                                           "    double total = applyDiscount(100.0, 15);\n"
                                           "    REQUIRE(total == 85.0);\n"
                                           "}\n")
                .hasValue());
    commitAllFiles(repo_root, "feat: initial discount calculator");

    // Commit 2: introduce integer division bug in applyDiscount.
    REQUIRE(
        storage::AtomicFile::writeText(repo_root / "src" / "calculator.cpp",
                                       "double applyDiscount(double price, int percent) {\n"
                                       "    // Bug: integer division percent / 100 truncates to 0\n"
                                       "    return price * (1.0 - (percent / 100));\n"
                                       "}\n")
            .hasValue());
    commitAllFiles(repo_root, "refactor: simplify discount formula");

    const auto log_path = repo_root / "failure.log";
    REQUIRE(storage::AtomicFile::writeText(
                log_path,
                "-------------------------------------------------------------------------------\n"
                "Discount calculation\n"
                "-------------------------------------------------------------------------------\n"
                "tests/test_calc.cpp(3): FAILED:\n"
                "  REQUIRE(total == 85.0)\n"
                "with expansion:\n"
                "  100.0 == 85.0\n"
                "#0 0x00401000 in applyDiscount at src/calculator.cpp:3\n")
                .hasValue());

    auto imp_res = core::InvestigationEngine::importFailure(repo_root, log_path);
    REQUIRE(imp_res.hasValue());

    const auto& artifacts = imp_res.value();
    REQUIRE_FALSE(artifacts.ranking.is_inconclusive);
    REQUIRE_FALSE(artifacts.ranking.suspects.empty());
    REQUIRE(artifacts.ranking.suspects.front().suspect_id == "applyDiscount");
    REQUIRE(artifacts.ranking.suspects.front().heuristic_score >= 60);
    REQUIRE(artifacts.jury_report.consensus_supporting >= 3);
    REQUIRE(artifacts.jury_report.total_juries == 5);

    const std::string md =
        reports::ReportGenerator::render(artifacts, reports::ReportFormat::MARKDOWN);
    const std::string html =
        reports::ReportGenerator::render(artifacts, reports::ReportFormat::HTML);
    const std::string json_str =
        reports::ReportGenerator::render(artifacts, reports::ReportFormat::JSON);
    REQUIRE(md.find("applyDiscount") != std::string::npos);
    REQUIRE(html.find("CODECOURT Investigation Report") != std::string::npos);
    REQUIRE(json_str.find("\"is_statistical_probability\": false") != std::string::npos);
}
