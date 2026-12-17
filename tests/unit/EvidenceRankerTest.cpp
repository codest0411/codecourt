#include <catch2/catch_test_macros.hpp>

#include "codecourt/evidence/EvidenceCollector.hpp"
#include "codecourt/ranking/EvidenceRanker.hpp"

using namespace codecourt::evidence;
using namespace codecourt::ranking;
using namespace codecourt::suspects;

TEST_CASE("EvidenceRanker enforces exact 6-factor weights and Defence deductions",
          "[unit][ranking]") {
    std::vector<SuspectCandidate> candidates = {
        {"BillingEngine::calculateTotal", "src/billing.cpp", 180, 195, "crime scene"}};

    EvidenceCollector col;
    col.addItem({"",
                 "art:stack",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::STACK_TRACE_INVOLVEMENT,
                 "StackTraceParser",
                 {"src/billing.cpp", 184, 184, ""},
                 "Frame #1",
                 25});
    col.addItem({"",
                 "art:cov",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::FAILED_TEST_COVERAGE,
                 "CoverageAnalyzer",
                 {"src/billing.cpp", 184, 184, ""},
                 "Exclusive failing coverage",
                 20});
    col.addItem({"",
                 "art:git",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::RELEVANT_GIT_CHANGES,
                 "GitHistoryAnalyzer",
                 {"src/billing.cpp", 180, 192, "abc123"},
                 "Modified HEAD~2",
                 15});
    col.addItem({"",
                 "art:dep",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::DEPENDENCY_PROXIMITY,
                 "SourceAnalyzer",
                 {"src/billing.cpp", 180, 195, ""},
                 "Direct callee",
                 14});
    col.addItem({"",
                 "art:repro",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::REPRODUCTION_EVIDENCE,
                 "ReproductionEngine",
                 {"src/billing.cpp", 184, 184, ""},
                 "Reproduced",
                 15});

    const auto res = EvidenceRanker::rank(candidates, col.items());
    REQUIRE_FALSE(res.is_inconclusive);
    REQUIRE(res.suspects.size() == 1);
    REQUIRE(res.suspects.front().heuristic_score == 89);
    REQUIRE_FALSE(res.suspects.front().is_statistical_probability);

    // Adding Defence contradiction subtracts penalty accurately.
    col.addItem({"",
                 "art:def1",
                 "BillingEngine::calculateTotal",
                 EvidencePolarity::DEFENCE,
                 RankingFactor::CONTRADICTION_PENALTY,
                 "CoverageAnalyzer",
                 {"src/billing.cpp", 184, 184, ""},
                 "Covered by passing sibling",
                 15});
    const auto penalized = EvidenceRanker::rank(candidates, col.items());
    REQUIRE(penalized.suspects.front().heuristic_score == 74);
    REQUIRE(penalized.suspects.front().breakdown.defence_penalty == 15);
}

TEST_CASE("EvidenceRanker deduplicates identical artifact_id citations across juries",
          "[unit][ranking]") {
    std::vector<SuspectCandidate> candidates = {
        {"calc::discount", "src/calc.cpp", 10, 20, "crime scene"}};

    EvidenceCollector col;
    // Two analyzers citing exact same (suspect, factor, artifact_id) must count once.
    col.addItem({"",
                 "art:shared_frame",
                 "calc::discount",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::STACK_TRACE_INVOLVEMENT,
                 "ExecutionJury",
                 {"src/calc.cpp", 14, 14, ""},
                 "Frame #0",
                 25});
    col.addItem({"",
                 "art:shared_frame",
                 "calc::discount",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::STACK_TRACE_INVOLVEMENT,
                 "SourceCodeJury",
                 {"src/calc.cpp", 14, 14, ""},
                 "Same frame seen in AST",
                 25});
    col.addItem({"",
                 "art:cov1",
                 "calc::discount",
                 EvidencePolarity::PROSECUTOR,
                 RankingFactor::FAILED_TEST_COVERAGE,
                 "TestCoverageJury",
                 {"src/calc.cpp", 10, 20, ""},
                 "Failing coverage",
                 20});

    const auto res = EvidenceRanker::rank(candidates, col.items());
    REQUIRE(res.deduplicated_artifact_count == 1);
    REQUIRE(res.suspects.front().breakdown.stack_trace_involvement == 25);
    REQUIRE(res.suspects.front().heuristic_score == 45);
}

TEST_CASE("EvidenceRanker triggers INCONCLUSIVE on weak, single-signal, or tied suspects",
          "[unit][ranking]") {
    SECTION("Zero suspects") {
        const auto res = EvidenceRanker::rank({}, {});
        REQUIRE(res.is_inconclusive);
    }

    SECTION("Score below 40 threshold") {
        std::vector<SuspectCandidate> candidates = {{"fnA", "a.cpp", 1, 5, ""}};
        EvidenceCollector col;
        col.addItem({"",
                     "art:1",
                     "fnA",
                     EvidencePolarity::PROSECUTOR,
                     RankingFactor::RELEVANT_GIT_CHANGES,
                     "Git",
                     {"a.cpp", 1, 5, ""},
                     "edit",
                     15});
        col.addItem({"",
                     "art:2",
                     "fnA",
                     EvidencePolarity::PROSECUTOR,
                     RankingFactor::DEPENDENCY_PROXIMITY,
                     "AST",
                     {"a.cpp", 1, 5, ""},
                     "dep",
                     10});
        const auto res = EvidenceRanker::rank(candidates, col.items());
        REQUIRE(res.is_inconclusive);
        REQUIRE(res.suspects.front().heuristic_score == 25);
    }

    SECTION("Single-signal isolation") {
        std::vector<SuspectCandidate> candidates = {{"fnA", "a.cpp", 1, 5, ""}};
        // Even if stack is 25 (<=40), test single signal guard: score 25 is also <40.
        EvidenceCollector col;
        col.addItem({"",
                     "art:1",
                     "fnA",
                     EvidencePolarity::PROSECUTOR,
                     RankingFactor::STACK_TRACE_INVOLVEMENT,
                     "Stack",
                     {"a.cpp", 1, 5, ""},
                     "s",
                     25});
        const auto res = EvidenceRanker::rank(candidates, col.items());
        REQUIRE(res.is_inconclusive);
    }

    SECTION("Deadlock tie within <= 3 points without reproduction") {
        std::vector<SuspectCandidate> candidates = {{"fnA", "a.cpp", 1, 5, ""},
                                                    {"fnB", "b.cpp", 1, 5, ""}};
        EvidenceCollector col;
        for (const auto& name : {"fnA", "fnB"}) {
            col.addItem({"",
                         std::string("art:s:") + name,
                         name,
                         EvidencePolarity::PROSECUTOR,
                         RankingFactor::STACK_TRACE_INVOLVEMENT,
                         "Stack",
                         {"", 1, 1, ""},
                         "s",
                         25});
            col.addItem({"",
                         std::string("art:c:") + name,
                         name,
                         EvidencePolarity::PROSECUTOR,
                         RankingFactor::FAILED_TEST_COVERAGE,
                         "Cov",
                         {"", 1, 1, ""},
                         "c",
                         20});
        }
        const auto res = EvidenceRanker::rank(candidates, col.items());
        REQUIRE(res.is_inconclusive);
    }
}
