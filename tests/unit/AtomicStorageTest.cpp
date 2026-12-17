#include <catch2/catch_test_macros.hpp>

#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/storage/AtomicFile.hpp"
#include "codecourt/storage/LocalStorage.hpp"

using namespace codecourt::platform;
using namespace codecourt::storage;

TEST_CASE("AtomicFile writes and reads cleanly without leaving temp files", "[unit][storage]") {
    auto ws_res = PlatformAbstraction::createIsolatedWorkspace("codecourt-atomic-test-");
    REQUIRE(ws_res.hasValue());

    const auto target = ws_res.value().path() / "nested" / "case.json";
    REQUIRE(AtomicFile::writeText(target, "{\"ok\":true}\n").hasValue());
    auto read_res = AtomicFile::readText(target);
    REQUIRE(read_res.hasValue());
    REQUIRE(read_res.value() == "{\"ok\":true}\n");

    // Verify no leftover .tmp files exist in target's parent directory.
    int count = 0;
    for (const auto& entry : std::filesystem::directory_iterator(target.parent_path())) {
        (void)entry;
        ++count;
    }
    REQUIRE(count == 1);
}

TEST_CASE("LocalStorage rejects path traversal in Case IDs", "[unit][storage][security]") {
    auto ws_res = PlatformAbstraction::createIsolatedWorkspace("codecourt-sec-test-");
    REQUIRE(ws_res.hasValue());

    LocalStorage storage(ws_res.value().path());
    REQUIRE(storage.initialize().hasValue());
    REQUIRE(storage.caseDir("../escape").hasError());
    REQUIRE(storage.caseDir("CC-2026-00001/../../bad").hasError());
    REQUIRE(storage.caseDir("CC-2026-00001").hasValue());
}
