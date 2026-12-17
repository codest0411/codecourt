#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

#include "codecourt/cases/Case.hpp"
#include "codecourt/cases/CaseManager.hpp"
#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/platform/Result.hpp"
#include "codecourt/ranking/ScoreBreakdown.hpp"
#include "codecourt/reasoning/ParallelJury.hpp"
#include "codecourt/reports/ReportGenerator.hpp"
#include "codecourt/reproduction/ReproductionEngine.hpp"
#include "codecourt/timeline/ExecutionTimeline.hpp"
#include "codecourt/verification/FixVerifier.hpp"

namespace codecourt::core {

/// @brief Cooperative cancellation token wired to SIGINT handling.
class CancellationToken {
public:
    void requestCancel() noexcept { cancelled_.store(true, std::memory_order_relaxed); }
    [[nodiscard]] bool isCancelled() const noexcept {
        return cancelled_.load(std::memory_order_relaxed);
    }

private:
    std::atomic<bool> cancelled_{false};
};

/// @brief Individual diagnostic check reported by `codecourt doctor`.
struct DoctorCheck {
    std::string name;
    bool ok{false};
    std::string status;  // ok | warn | missing
    std::string detail;
    std::string remediation;
};

/// @brief Complete local environment verification report (`codecourt doctor`).
struct DoctorReport {
    bool healthy{true};
    std::vector<DoctorCheck> checks;
};

/// @brief Options controlling `codecourt investigate` and `codecourt analyze`.
struct InvestigationOptions {
    std::filesystem::path project_root{"."};
    std::string test_filter;
    std::filesystem::path input_file;
    std::string revision;
    std::chrono::seconds timeout{120};
    bool dry_run{false};
    bool run_reproduction{true};
};

/// @brief Top-level CODECOURT investigation pipeline coordinator.
class InvestigationEngine {
public:
    /// @brief Runs environment diagnostics (`codecourt doctor`).
    [[nodiscard]] static DoctorReport runDoctor(const std::filesystem::path& project_root);

    /// @brief Runs end-to-end investigation: test/input ingestion, AST/Git analysis, Parallel Jury,
    /// ranking, and reproduction.
    [[nodiscard]] static platform::Result<reports::InvestigationArtifacts> investigate(
        const InvestigationOptions& options, const CancellationToken* cancel_token = nullptr);

    /// @brief Runs static project/Git analysis and updates or creates a case (`codecourt analyze`).
    [[nodiscard]] static platform::Result<reports::InvestigationArtifacts> analyze(
        const InvestigationOptions& options, const std::string& existing_case_id = "");

    /// @brief Imports an external test/trace log or exported bundle into a Case (`codecourt
    /// import`).
    [[nodiscard]] static platform::Result<reports::InvestigationArtifacts> importFailure(
        const std::filesystem::path& project_root, const std::filesystem::path& input_path,
        const std::string& test_filter = "", bool dry_run = false);

    /// @brief Loads all persisted artifacts for an existing Case ID.
    [[nodiscard]] static platform::Result<reports::InvestigationArtifacts> loadArtifacts(
        const std::filesystem::path& project_root, std::string_view case_id);

    /// @brief Executes reproduction on an existing Case and updates scores/evidence (`codecourt
    /// reproduce`).
    [[nodiscard]] static platform::Result<reproduction::ReproductionResult> reproduceCase(
        const std::filesystem::path& project_root, std::string_view case_id,
        const std::string& revision, std::chrono::seconds timeout, bool dry_run);

    /// @brief Verifies a working-tree fix on an existing Case (`codecourt verify-fix`).
    [[nodiscard]] static platform::Result<verification::VerificationResult> verifyFix(
        const std::filesystem::path& project_root, std::string_view case_id,
        const std::string& test_filter, std::chrono::seconds timeout, bool dry_run);
};

}  // namespace codecourt::core
