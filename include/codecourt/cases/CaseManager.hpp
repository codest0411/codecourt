#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "codecourt/cases/Case.hpp"
#include "codecourt/platform/Result.hpp"
#include "codecourt/storage/LocalStorage.hpp"

namespace codecourt::cases {

/// @brief Result of comparing two historical cases (`codecourt compare`).
struct CaseComparison {
    std::string case_a_id;
    std::string case_b_id;
    bool same_bug_dna{false};
    bool same_top_suspect{false};
    std::vector<std::string> shared_files;
    std::vector<std::string> shared_suspects;
    std::string summary;
};

/// @brief Manages case creation, loading, listing, 10-state transitions, and index updates.
class CaseManager {
public:
    explicit CaseManager(storage::LocalStorage storage);

    /// @brief Creates and persists a new Case in CREATED status with a unique CC-YYYY-NNNNN ID.
    [[nodiscard]] platform::Result<Case> createCase(std::string title, CrimeScene crime_scene,
                                                    bool dry_run = false) const;

    /// @brief Loads an existing Case by ID from .codecourt/cases/<id>/case.json.
    [[nodiscard]] platform::Result<Case> loadCase(std::string_view case_id) const;

    /// @brief Persists an updated Case atomically and refreshes .codecourt/index.json.
    [[nodiscard]] platform::Result<void> saveCase(const Case& case_record,
                                                  bool dry_run = false) const;

    /// @brief Transitions a Case to next_status if valid per the 10-state lifecycle rules.
    [[nodiscard]] platform::Result<Case> transition(Case& case_record, CaseStatus next_status,
                                                    std::string reason = "",
                                                    bool dry_run = false) const;

    /// @brief Lists all cases sorted deterministically by case_id.
    [[nodiscard]] platform::Result<std::vector<CaseIndexEntry>> listCases() const;

    /// @brief Compares two existing cases for shared suspects, files, and Bug DNA.
    [[nodiscard]] platform::Result<CaseComparison> compareCases(std::string_view case_a_id,
                                                                std::string_view case_b_id) const;

    /// @brief Accesses the underlying LocalStorage.
    [[nodiscard]] const storage::LocalStorage& storage() const noexcept { return storage_; }

private:
    [[nodiscard]] std::string nextCaseIdLocked() const;
    [[nodiscard]] platform::Result<void> updateIndex(const Case& case_record) const;

    storage::LocalStorage storage_;
};

}  // namespace codecourt::cases
