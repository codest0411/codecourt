#include <catch2/catch_test_macros.hpp>

#include "codecourt/cases/CaseManager.hpp"
#include "codecourt/platform/PlatformAbstraction.hpp"

using namespace codecourt::cases;
using namespace codecourt::storage;
using namespace codecourt::platform;

TEST_CASE("CaseStatus enforces 10-state transition table", "[unit][cases]") {
    REQUIRE(isValidTransition(CaseStatus::CREATED, CaseStatus::COLLECTING_EVIDENCE));
    REQUIRE(isValidTransition(CaseStatus::CREATED, CaseStatus::CLOSED));
    REQUIRE_FALSE(isValidTransition(CaseStatus::CREATED, CaseStatus::FIX_VERIFIED));
    REQUIRE_FALSE(isValidTransition(CaseStatus::CREATED, CaseStatus::REOPENED));

    REQUIRE(isValidTransition(CaseStatus::COLLECTING_EVIDENCE, CaseStatus::ANALYSING));
    REQUIRE(isValidTransition(CaseStatus::ANALYSING, CaseStatus::AWAITING_REPRODUCTION));
    REQUIRE(isValidTransition(CaseStatus::AWAITING_REPRODUCTION, CaseStatus::REPRODUCED));
    REQUIRE(isValidTransition(CaseStatus::REPRODUCED, CaseStatus::AWAITING_FIX));
    REQUIRE(isValidTransition(CaseStatus::AWAITING_FIX, CaseStatus::FIX_VERIFIED));
    REQUIRE(isValidTransition(CaseStatus::FIX_VERIFIED, CaseStatus::CLOSED));
    REQUIRE(isValidTransition(CaseStatus::CLOSED, CaseStatus::REOPENED));
    REQUIRE(isValidTransition(CaseStatus::REOPENED, CaseStatus::COLLECTING_EVIDENCE));
}

TEST_CASE("CaseManager creates, persists, transitions, lists, and compares cases",
          "[unit][cases]") {
    auto ws_res = PlatformAbstraction::createIsolatedWorkspace("codecourt-casemgr-test-");
    REQUIRE(ws_res.hasValue());

    LocalStorage storage(ws_res.value().path());
    CaseManager mgr(storage);

    CrimeScene cs1{"BillingTest.DiscountRounding", "src/billing.cpp", 184,
                   "BillingEngine::calculateTotal", "Expected 89.90, observed 89.00"};
    auto c1_res = mgr.createCase("Discount rounding bug", cs1);
    REQUIRE(c1_res.hasValue());
    auto c1 = c1_res.value();
    REQUIRE(c1.case_id.starts_with("CC-"));
    REQUIRE(c1.status == CaseStatus::CREATED);

    // Illegal transition must fail cleanly.
    auto bad_tr = mgr.transition(c1, CaseStatus::FIX_VERIFIED, "illegal");
    REQUIRE(bad_tr.hasError());

    REQUIRE(mgr.transition(c1, CaseStatus::COLLECTING_EVIDENCE, "start").hasValue());
    REQUIRE(mgr.transition(c1, CaseStatus::ANALYSING, "analyze").hasValue());
    c1.verdict.top_suspect = "BillingEngine::calculateTotal";
    c1.verdict.heuristic_score = 85;
    c1.bug_dna.fingerprint = "dna:narrowing_cast:v1:1234";
    REQUIRE(mgr.saveCase(c1).hasValue());

    auto loaded = mgr.loadCase(c1.case_id);
    REQUIRE(loaded.hasValue());
    REQUIRE(loaded.value().status == CaseStatus::ANALYSING);
    REQUIRE(loaded.value().verdict.top_suspect == "BillingEngine::calculateTotal");

    auto c2_res = mgr.createCase("Second rounding bug", cs1);
    REQUIRE(c2_res.hasValue());
    auto c2 = c2_res.value();
    c2.verdict.top_suspect = "BillingEngine::calculateTotal";
    c2.bug_dna.fingerprint = "dna:narrowing_cast:v1:1234";
    REQUIRE(mgr.saveCase(c2).hasValue());

    auto list_res = mgr.listCases();
    REQUIRE(list_res.hasValue());
    REQUIRE(list_res.value().size() == 2);

    auto cmp_res = mgr.compareCases(c1.case_id, c2.case_id);
    REQUIRE(cmp_res.hasValue());
    REQUIRE(cmp_res.value().same_bug_dna);
    REQUIRE(cmp_res.value().same_top_suspect);

    // Deleting index.json must not collide with existing CC-YYYY-00001 / 00002 directories.
    std::filesystem::remove(storage.storeRoot() / "index.json");
    auto c3_res = mgr.createCase("Third bug after missing index", cs1);
    REQUIRE(c3_res.hasValue());
    REQUIRE(c3_res.value().case_id != c1.case_id);
    REQUIRE(c3_res.value().case_id != c2.case_id);
}
