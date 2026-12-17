#include "codecourt/cases/CaseManager.hpp"

#include <algorithm>
#include <iomanip>
#include <set>
#include <sstream>

#include "codecourt/platform/PlatformAbstraction.hpp"

namespace codecourt::cases {

std::string toString(CaseStatus status) {
    switch (status) {
        case CaseStatus::CREATED:
            return "CREATED";
        case CaseStatus::COLLECTING_EVIDENCE:
            return "COLLECTING_EVIDENCE";
        case CaseStatus::ANALYSING:
            return "ANALYSING";
        case CaseStatus::AWAITING_REPRODUCTION:
            return "AWAITING_REPRODUCTION";
        case CaseStatus::REPRODUCED:
            return "REPRODUCED";
        case CaseStatus::INCONCLUSIVE:
            return "INCONCLUSIVE";
        case CaseStatus::AWAITING_FIX:
            return "AWAITING_FIX";
        case CaseStatus::FIX_VERIFIED:
            return "FIX_VERIFIED";
        case CaseStatus::CLOSED:
            return "CLOSED";
        case CaseStatus::REOPENED:
            return "REOPENED";
    }
    return "CREATED";
}

std::optional<CaseStatus> parseCaseStatus(std::string_view text) {
    if (text == "CREATED")
        return CaseStatus::CREATED;
    if (text == "COLLECTING_EVIDENCE")
        return CaseStatus::COLLECTING_EVIDENCE;
    if (text == "ANALYSING")
        return CaseStatus::ANALYSING;
    if (text == "AWAITING_REPRODUCTION")
        return CaseStatus::AWAITING_REPRODUCTION;
    if (text == "REPRODUCED")
        return CaseStatus::REPRODUCED;
    if (text == "INCONCLUSIVE")
        return CaseStatus::INCONCLUSIVE;
    if (text == "AWAITING_FIX")
        return CaseStatus::AWAITING_FIX;
    if (text == "FIX_VERIFIED")
        return CaseStatus::FIX_VERIFIED;
    if (text == "CLOSED")
        return CaseStatus::CLOSED;
    if (text == "REOPENED")
        return CaseStatus::REOPENED;
    return std::nullopt;
}

bool isValidTransition(CaseStatus from, CaseStatus to) noexcept {
    switch (from) {
        case CaseStatus::CREATED:
            return to == CaseStatus::COLLECTING_EVIDENCE || to == CaseStatus::CLOSED;
        case CaseStatus::COLLECTING_EVIDENCE:
            return to == CaseStatus::ANALYSING || to == CaseStatus::INCONCLUSIVE;
        case CaseStatus::ANALYSING:
            return to == CaseStatus::AWAITING_REPRODUCTION || to == CaseStatus::INCONCLUSIVE;
        case CaseStatus::AWAITING_REPRODUCTION:
            return to == CaseStatus::REPRODUCED || to == CaseStatus::AWAITING_FIX ||
                   to == CaseStatus::INCONCLUSIVE;
        case CaseStatus::REPRODUCED:
            return to == CaseStatus::AWAITING_FIX || to == CaseStatus::FIX_VERIFIED ||
                   to == CaseStatus::INCONCLUSIVE;
        case CaseStatus::INCONCLUSIVE:
            return to == CaseStatus::REOPENED || to == CaseStatus::CLOSED;
        case CaseStatus::AWAITING_FIX:
            return to == CaseStatus::FIX_VERIFIED || to == CaseStatus::REOPENED;
        case CaseStatus::FIX_VERIFIED:
            return to == CaseStatus::CLOSED || to == CaseStatus::REOPENED;
        case CaseStatus::CLOSED:
            return to == CaseStatus::REOPENED;
        case CaseStatus::REOPENED:
            return to == CaseStatus::COLLECTING_EVIDENCE;
    }
    return false;
}

nlohmann::json toJson(const Case& c) {
    nlohmann::json history_arr = nlohmann::json::array();
    for (const auto& entry : c.history) {
        nlohmann::json h = {
            {"from", toString(entry.from)}, {"to", toString(entry.to)}, {"at", entry.at}};
        if (!entry.reason.empty()) {
            h["reason"] = entry.reason;
        }
        history_arr.push_back(std::move(h));
    }

    return nlohmann::json{
        {"schema_version", c.schema_version},
        {"case_id", c.case_id},
        {"title", c.title},
        {"status", toString(c.status)},
        {"created_at", c.created_at},
        {"updated_at", c.updated_at},
        {"crime_scene",
         {{"test_name", c.crime_scene.test_name},
          {"file", c.crime_scene.file},
          {"line", c.crime_scene.line},
          {"function", c.crime_scene.function},
          {"failure_summary", c.crime_scene.failure_summary}}},
        {"bug_dna",
         {{"fingerprint", c.bug_dna.fingerprint}, {"family_path", c.bug_dna.family_path}}},
        {"verdict",
         {{"outcome", c.verdict.outcome},
          {"top_suspect", c.verdict.top_suspect},
          {"heuristic_score", c.verdict.heuristic_score},
          {"max_score", c.verdict.max_score},
          {"is_statistical_probability", false},
          {"jury_support", c.verdict.jury_support},
          {"jury_combined_score", c.verdict.jury_combined_score},
          {"inconclusive_reason", c.verdict.inconclusive_reason}}},
        {"history", std::move(history_arr)}};
}

Case caseFromJson(const nlohmann::json& j) {
    Case c;
    c.schema_version = j.value("schema_version", "1.0.0");
    c.case_id = j.value("case_id", "");
    c.title = j.value("title", "");
    if (auto parsed = parseCaseStatus(j.value("status", "CREATED")); parsed.has_value()) {
        c.status = *parsed;
    }
    c.created_at = j.value("created_at", "");
    c.updated_at = j.value("updated_at", "");

    if (j.contains("crime_scene") && j["crime_scene"].is_object()) {
        const auto& cs = j["crime_scene"];
        c.crime_scene.test_name = cs.value("test_name", "");
        c.crime_scene.file = cs.value("file", "");
        c.crime_scene.line = cs.value("line", 0);
        c.crime_scene.function = cs.value("function", "");
        c.crime_scene.failure_summary = cs.value("failure_summary", "");
    }
    if (j.contains("bug_dna") && j["bug_dna"].is_object()) {
        const auto& dna = j["bug_dna"];
        c.bug_dna.fingerprint = dna.value("fingerprint", "");
        if (dna.contains("family_path") && dna["family_path"].is_array()) {
            c.bug_dna.family_path = dna["family_path"].get<std::vector<std::string>>();
        }
    }
    if (j.contains("verdict") && j["verdict"].is_object()) {
        const auto& v = j["verdict"];
        c.verdict.outcome = v.value("outcome", "PENDING");
        c.verdict.top_suspect = v.value("top_suspect", "");
        c.verdict.heuristic_score = v.value("heuristic_score", 0);
        c.verdict.max_score = v.value("max_score", 100);
        c.verdict.is_statistical_probability = false;
        c.verdict.jury_support = v.value("jury_support", "");
        c.verdict.jury_combined_score = v.value("jury_combined_score", 0);
        c.verdict.inconclusive_reason = v.value("inconclusive_reason", "");
    }
    if (j.contains("history") && j["history"].is_array()) {
        for (const auto& item : j["history"]) {
            CaseHistoryEntry entry;
            if (auto f = parseCaseStatus(item.value("from", "CREATED")); f.has_value()) {
                entry.from = *f;
            }
            if (auto t = parseCaseStatus(item.value("to", "CREATED")); t.has_value()) {
                entry.to = *t;
            }
            entry.at = item.value("at", "");
            entry.reason = item.value("reason", "");
            c.history.push_back(std::move(entry));
        }
    }
    return c;
}

CaseManager::CaseManager(storage::LocalStorage storage) : storage_(std::move(storage)) {}

std::string CaseManager::nextCaseIdLocked() const {
    const auto now_iso = platform::PlatformAbstraction::currentUtcIso8601();
    const std::string year = now_iso.size() >= 4U ? now_iso.substr(0, 4) : "2026";
    int next_seq = 1;

    const auto index_path = storage_.storeRoot() / "index.json";
    auto idx_res = storage_.readJson(index_path);
    if (idx_res && idx_res.value().contains("next_sequence") &&
        idx_res.value()["next_sequence"].is_number_integer()) {
        next_seq = idx_res.value()["next_sequence"].get<int>();
    }

    // Also guard against existing case directories if index.json was missing or stale.
    std::error_code ec;
    const auto cases_dir = storage_.storeRoot() / "cases";
    if (std::filesystem::exists(cases_dir, ec) && std::filesystem::is_directory(cases_dir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(cases_dir, ec)) {
            if (!entry.is_directory(ec)) {
                continue;
            }
            const auto dirname = entry.path().filename().string();
            const auto dash = dirname.rfind('-');
            if (dirname.starts_with("CC-") && dash != std::string::npos) {
                try {
                    const int existing_seq = std::stoi(dirname.substr(dash + 1));
                    if (existing_seq >= next_seq) {
                        next_seq = existing_seq + 1;
                    }
                } catch (...) {
                }
            }
        }
    }

    std::ostringstream oss;
    oss << "CC-" << year << "-" << std::setw(5) << std::setfill('0') << next_seq;
    return oss.str();
}

platform::Result<void> CaseManager::updateIndex(const Case& case_record) const {
    const auto index_path = storage_.storeRoot() / "index.json";
    nlohmann::json idx_doc = {
        {"schema_version", "1.0.0"}, {"next_sequence", 1}, {"cases", nlohmann::json::array()}};
    if (std::filesystem::exists(index_path)) {
        auto existing = storage_.readJson(index_path);
        if (existing) {
            idx_doc = existing.value();
        }
    }

    int max_seq = idx_doc.value("next_sequence", 1) - 1;
    auto cases_arr = idx_doc.value("cases", nlohmann::json::array());
    bool replaced = false;

    nlohmann::json entry = {{"case_id", case_record.case_id},
                            {"title", case_record.title},
                            {"status", toString(case_record.status)},
                            {"created_at", case_record.created_at},
                            {"updated_at", case_record.updated_at},
                            {"top_suspect", case_record.verdict.top_suspect},
                            {"heuristic_score", case_record.verdict.heuristic_score},
                            {"dna_fingerprint", case_record.bug_dna.fingerprint}};

    for (auto& item : cases_arr) {
        if (item.value("case_id", "") == case_record.case_id) {
            item = entry;
            replaced = true;
            break;
        }
    }
    if (!replaced) {
        cases_arr.push_back(entry);
        // Parse sequence from CC-YYYY-NNNNN
        const auto pos = case_record.case_id.rfind('-');
        if (pos != std::string::npos) {
            try {
                const int seq = std::stoi(case_record.case_id.substr(pos + 1));
                if (seq > max_seq) {
                    max_seq = seq;
                }
            } catch (...) {
            }
        }
    }

    idx_doc["next_sequence"] = max_seq + 1;
    idx_doc["cases"] = std::move(cases_arr);
    return storage_.writeJson(index_path, idx_doc);
}

platform::Result<Case> CaseManager::createCase(std::string title, CrimeScene crime_scene,
                                               bool dry_run) const {
    if (!dry_run) {
        auto init_res = storage_.initialize(false);
        if (!init_res) {
            return platform::Result<Case>::err(init_res.error());
        }
    }

    const auto now = platform::PlatformAbstraction::currentUtcIso8601();
    Case c;
    c.case_id = nextCaseIdLocked();
    c.title = std::move(title);
    c.status = CaseStatus::CREATED;
    c.created_at = now;
    c.updated_at = now;
    c.crime_scene = std::move(crime_scene);

    if (!dry_run) {
        auto save_res = saveCase(c, false);
        if (!save_res) {
            return platform::Result<Case>::err(save_res.error());
        }
    }
    return platform::Result<Case>::ok(std::move(c));
}

platform::Result<Case> CaseManager::loadCase(std::string_view case_id) const {
    auto dir_res = storage_.caseDir(case_id);
    if (!dir_res) {
        return platform::Result<Case>::err(dir_res.error());
    }
    const auto case_file = dir_res.value() / "case.json";
    if (!std::filesystem::exists(case_file)) {
        return platform::Result<Case>::err(
            platform::DiagnosticError{platform::ErrorCode::CASE_NOT_FOUND, "cases",
                                      "Case not found: '" + std::string(case_id) + "'",
                                      "Run `codecourt cases` to list available Case IDs."});
    }
    auto json_res = storage_.readJson(case_file);
    if (!json_res) {
        return platform::Result<Case>::err(json_res.error());
    }
    return platform::Result<Case>::ok(caseFromJson(json_res.value()));
}

platform::Result<void> CaseManager::saveCase(const Case& case_record, bool dry_run) const {
    if (dry_run) {
        return platform::Result<void>::ok();
    }
    auto dir_res = storage_.caseDir(case_record.case_id);
    if (!dir_res) {
        return platform::Result<void>::err(dir_res.error());
    }
    auto write_res = storage_.writeJson(dir_res.value() / "case.json", toJson(case_record));
    if (!write_res) {
        return write_res;
    }
    return updateIndex(case_record);
}

platform::Result<Case> CaseManager::transition(Case& case_record, CaseStatus next_status,
                                               std::string reason, bool dry_run) const {
    if (!isValidTransition(case_record.status, next_status)) {
        return platform::Result<Case>::err(platform::DiagnosticError{
            platform::ErrorCode::INVALID_STATE_TRANSITION, "cases",
            "Illegal case transition from " + toString(case_record.status) + " to " +
                toString(next_status),
            "Follow the 10-state case lifecycle in docs/CASE_FORMAT.md."});
    }

    const auto now = platform::PlatformAbstraction::currentUtcIso8601();
    case_record.history.push_back(
        CaseHistoryEntry{case_record.status, next_status, now, std::move(reason)});
    case_record.status = next_status;
    case_record.updated_at = now;

    if (!dry_run) {
        auto save_res = saveCase(case_record, false);
        if (!save_res) {
            return platform::Result<Case>::err(save_res.error());
        }
    }
    return platform::Result<Case>::ok(case_record);
}

platform::Result<std::vector<CaseIndexEntry>> CaseManager::listCases() const {
    std::vector<CaseIndexEntry> out;
    const auto index_path = storage_.storeRoot() / "index.json";
    if (!std::filesystem::exists(index_path)) {
        return platform::Result<std::vector<CaseIndexEntry>>::ok(std::move(out));
    }

    auto idx_res = storage_.readJson(index_path);
    if (!idx_res) {
        return platform::Result<std::vector<CaseIndexEntry>>::err(idx_res.error());
    }

    if (idx_res.value().contains("cases") && idx_res.value()["cases"].is_array()) {
        for (const auto& item : idx_res.value()["cases"]) {
            CaseIndexEntry entry;
            entry.case_id = item.value("case_id", "");
            entry.title = item.value("title", "");
            if (auto st = parseCaseStatus(item.value("status", "CREATED")); st.has_value()) {
                entry.status = *st;
            }
            entry.created_at = item.value("created_at", "");
            entry.updated_at = item.value("updated_at", "");
            entry.top_suspect = item.value("top_suspect", "");
            entry.heuristic_score = item.value("heuristic_score", 0);
            entry.dna_fingerprint = item.value("dna_fingerprint", "");
            out.push_back(std::move(entry));
        }
    }

    std::sort(out.begin(), out.end(), [](const CaseIndexEntry& a, const CaseIndexEntry& b) {
        return a.case_id < b.case_id;
    });
    return platform::Result<std::vector<CaseIndexEntry>>::ok(std::move(out));
}

platform::Result<CaseComparison> CaseManager::compareCases(std::string_view case_a_id,
                                                           std::string_view case_b_id) const {
    auto a_res = loadCase(case_a_id);
    if (!a_res) {
        return platform::Result<CaseComparison>::err(a_res.error());
    }
    auto b_res = loadCase(case_b_id);
    if (!b_res) {
        return platform::Result<CaseComparison>::err(b_res.error());
    }

    const auto& a = a_res.value();
    const auto& b = b_res.value();

    CaseComparison cmp;
    cmp.case_a_id = a.case_id;
    cmp.case_b_id = b.case_id;
    cmp.same_bug_dna =
        !a.bug_dna.fingerprint.empty() && a.bug_dna.fingerprint == b.bug_dna.fingerprint;
    cmp.same_top_suspect =
        !a.verdict.top_suspect.empty() && a.verdict.top_suspect == b.verdict.top_suspect;

    if (!a.crime_scene.file.empty() && a.crime_scene.file == b.crime_scene.file) {
        cmp.shared_files.push_back(a.crime_scene.file);
    }

    auto read_suspects = [this](std::string_view cid) {
        std::set<std::string> names;
        auto dir_res = storage_.caseDir(cid);
        if (!dir_res) {
            return names;
        }
        const auto path = dir_res.value() / "suspects.json";
        if (!std::filesystem::exists(path)) {
            return names;
        }
        auto j_res = storage_.readJson(path);
        if (j_res && j_res.value().contains("suspects") && j_res.value()["suspects"].is_array()) {
            for (const auto& s : j_res.value()["suspects"]) {
                const auto name = s.value("suspect_id", "");
                if (!name.empty()) {
                    names.insert(name);
                }
            }
        }
        return names;
    };

    const auto set_a = read_suspects(case_a_id);
    const auto set_b = read_suspects(case_b_id);
    for (const auto& name : set_a) {
        if (set_b.contains(name)) {
            cmp.shared_suspects.push_back(name);
        }
    }

    std::ostringstream oss;
    oss << "Compared " << cmp.case_a_id << " (" << a.verdict.top_suspect << ", "
        << a.verdict.heuristic_score << "/100) vs " << cmp.case_b_id << " ("
        << b.verdict.top_suspect << ", " << b.verdict.heuristic_score
        << "/100): " << (cmp.same_bug_dna ? "Matching Bug DNA; " : "Distinct Bug DNA; ")
        << cmp.shared_suspects.size() << " shared suspect(s).";
    cmp.summary = oss.str();

    return platform::Result<CaseComparison>::ok(std::move(cmp));
}

}  // namespace codecourt::cases
