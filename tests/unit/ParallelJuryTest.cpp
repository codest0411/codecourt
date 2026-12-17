#include <catch2/catch_test_macros.hpp>

#include "codecourt/evidence/EvidenceCollector.hpp"
#include "codecourt/ranking/EvidenceRanker.hpp"
#include "codecourt/reasoning/ParallelJury.hpp"

using namespace codecourt::evidence;
using namespace codecourt::ranking;
using namespace codecourt::reasoning;
using namespace codecourt::suspects;

TEST_CASE("ParallelJuryEngine runs 5 juries, preserves conflicts, and deduplicates citations",
          "[unit][reasoning]") {
    std::vector<SuspectCandidate> candidates = {
        {"BillingEngine::calculateTotal", "src/billing.cpp", 180, 195, "crime scene"}};

    EvidenceCollector col;
    col.addItem({"",
                 "art:shared",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::STACK_TRACE_INVOLVEMENT,
                 "StackTraceParser",
                 {"src/billing.cpp", 184, 184, ""},
                 "Frame #1",
                 25});
    col.addItem({"",
                 "art:shared",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::DEPENDENCY_PROXIMITY,
                 "SourceCodeJury",
                 {"src/billing.cpp", 184, 184, ""},
                 "AST narrowing cast",
                 14});
    col.addItem({"",
                 "art:git",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::RELEVANT_GIT_CHANGES,
                 "GitHistoryAnalyzer",
                 {"src/billing.cpp", 180, 192, "sha1"},
                 "Recent discount diff",
                 15});
    col.addItem({"",
                 "art:cov",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::FAILED_TEST_COVERAGE,
                 "CoverageAnalyzer",
                 {"src/billing.cpp", 184, 184, ""},
                 "Executed by failing test",
                 20});
    col.addItem({"",
                 "art:def_cov",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::DEFENCE,
                 RankingFactor::CONTRADICTION_PENALTY,
                 "CoverageAnalyzer",
                 {"src/billing.cpp", 184, 184, ""},
                 "Also executed by passing sibling tests",
                 15});

    const auto rank_res = EvidenceRanker::rank(candidates, col.items());
    REQUIRE(rank_res.suspects.size() == 1);

    const auto jury = ParallelJuryEngine::evaluate(rank_res.suspects.front(), col.items(), true);
    REQUIRE(jury.total_juries == 5);
    REQUIRE(jury.verdicts.size() == 5);
    REQUIRE_FALSE(jury.is_statistical_probability);
    // J1 (Git), J2 (Exec), J3 (Source) support; J4 (Coverage) conflicts; J5 (Regression) abstains.
    REQUIRE(jury.consensus_supporting == 3);
    REQUIRE(jury.merged_duplicate_citations >= 1);

    bool saw_conflict = false;
    for (const auto& v : jury.verdicts) {
        if (v.jury_id == "J4" && v.stance == JuryStance::CONFLICT) {
            saw_conflict = true;
        }
    }
    REQUIRE(saw_conflict);
}
