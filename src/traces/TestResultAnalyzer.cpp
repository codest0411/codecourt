#include "codecourt/traces/TestResultAnalyzer.hpp"

#include <re2/re2.h>

#include <sstream>
#include <vector>

#include "codecourt/platform/PlatformAbstraction.hpp"

namespace codecourt::traces {

namespace {

std::vector<std::string> splitLines(std::string_view text) {
    std::vector<std::string> lines;
    std::istringstream iss{std::string(text)};
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

bool matchesFilter(std::string_view name, std::string_view filter) {
    if (filter.empty()) {
        return true;
    }
    return name.find(filter) != std::string_view::npos;
}

}  // namespace

TestSuiteResult TestResultAnalyzer::parseOutput(std::string_view raw_output,
                                                std::string_view test_filter) {
    TestSuiteResult suite;

    // Catch2 patterns:
    //   test_file.cpp(42): FAILED:
    //   <TestName>
    //   ... with expansion: ...
    static const RE2 kCatch2XmlTestCaseRe(
        R"RE(<TestCase\s+name="([^"]+)"(?:\s+tags="[^"]*")?\s+filename="([^"]+)"\s+line="(\d+)")RE");
    static const RE2 kCatch2XmlResultRe(R"RE(<OverallResult\s+success="(true|false)")RE");
    static const RE2 kCatch2TextHeaderRe(R"(^[-=]{5,}$)");
    static const RE2 kCatch2FailLocRe(
        R"RE(^\s*([A-Za-z0-9_./\\:-]+\.(?:cpp|cc|cxx|c|hpp|h))[:(](\d+)\)?:\s*FAILED:)RE");
    static const RE2 kCatch2SectionRe(R"(^\s*([A-Za-z0-9_.:/\- ]+)\s*$)");

    // GoogleTest patterns:
    //   [  FAILED  ] Suite.Test (1 ms)
    //   [       OK ] Suite.Test (1 ms)
    //   file.cpp(42): error: Expected equality of these values:
    static const RE2 kGTestOkRe(R"(^\[\s*OK\s*\]\s+([^\s(]+))");
    static const RE2 kGTestFailRe(R"(^\[\s*FAILED\s*\]\s+([^\s(,]+))");
    static const RE2 kGTestErrLocRe(
        R"RE(^\s*([A-Za-z0-9_./\\:-]+\.(?:cpp|cc|cxx|c|hpp|h))[:(](\d+)\)?:\s*(?:error|Failure):\s*(.*)$)RE");

    // CTest patterns:
    //   1/2 Test #1: CalcTests ........................***Failed    0.01 sec
    //   1/2 Test #1: CalcTests ........................   Passed    0.01 sec
    static const RE2 kCTestPassRe(R"(Test\s+#\d+:\s*([^\s.]+)\s+\.+\s*Passed)");
    static const RE2 kCTestFailRe(R"(Test\s+#\d+:\s*([^\s.]+)\s+\.+\*+Failed)");

    const auto lines = splitLines(raw_output);

    std::string pending_gtest_file;
    int pending_gtest_line = 0;
    std::string pending_gtest_msg;

    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string& line = lines[i];

        std::string name;
        std::string file;
        int line_num = 0;
        std::string msg;
        std::string success_str;

        if (RE2::PartialMatch(line, kCatch2XmlTestCaseRe, &name, &file, &line_num)) {
            bool passed = true;
            std::string summary;
            for (std::size_t j = i + 1; j < lines.size(); ++j) {
                if (lines[j].find("</TestCase>") != std::string::npos) {
                    break;
                }
                if (RE2::PartialMatch(lines[j], kCatch2XmlResultRe, &success_str)) {
                    passed = (success_str == "true");
                }
                if (lines[j].find("<Expression") != std::string::npos && summary.empty()) {
                    summary = lines[j];
                }
            }
            if (matchesFilter(name, test_filter)) {
                TestCaseOutcome outcome;
                outcome.test_name = name;
                outcome.framework = "catch2";
                outcome.passed = passed;
                outcome.file = platform::PlatformAbstraction::normalizePathString(file);
                outcome.line = line_num;
                outcome.failure_summary =
                    passed ? "" : (summary.empty() ? "Catch2 assertion failed" : summary);
                suite.outcomes.push_back(outcome);
                if (!passed) {
                    suite.failures.push_back(outcome);
                }
            }
            continue;
        }

        if (RE2::PartialMatch(line, kCatch2FailLocRe, &file, &line_num)) {
            std::string test_name = "Catch2Test";
            for (std::size_t back = 1; back <= 10 && back <= i; ++back) {
                const std::size_t idx = i - back;
                if (RE2::PartialMatch(lines[idx], kCatch2TextHeaderRe) && idx >= 1) {
                    std::string candidate;
                    if (RE2::PartialMatch(lines[idx - 1], kCatch2SectionRe, &candidate) &&
                        !RE2::PartialMatch(candidate, kCatch2TextHeaderRe)) {
                        test_name = candidate;
                        break;
                    }
                }
            }
            std::string summary = "Catch2 assertion failed";
            for (std::size_t j = i + 1; j < lines.size() && j <= i + 6; ++j) {
                if (lines[j].find("with expansion:") != std::string::npos && j + 1 < lines.size()) {
                    summary = lines[j + 1];
                    break;
                }
                if (!lines[j].empty() && lines[j].find("REQUIRE") != std::string::npos) {
                    summary = lines[j];
                }
            }
            if (matchesFilter(test_name, test_filter)) {
                TestCaseOutcome outcome;
                outcome.test_name = test_name;
                outcome.framework = "catch2";
                outcome.passed = false;
                outcome.file = platform::PlatformAbstraction::normalizePathString(file);
                outcome.line = line_num;
                outcome.failure_summary = summary;
                outcome.raw_excerpt = line;
                suite.outcomes.push_back(outcome);
                suite.failures.push_back(outcome);
            }
            continue;
        }

        if (RE2::PartialMatch(line, kGTestErrLocRe, &file, &line_num, &msg)) {
            pending_gtest_file = platform::PlatformAbstraction::normalizePathString(file);
            pending_gtest_line = line_num;
            pending_gtest_msg = msg;
            continue;
        }

        if (RE2::PartialMatch(line, kGTestOkRe, &name)) {
            if (matchesFilter(name, test_filter)) {
                TestCaseOutcome outcome;
                outcome.test_name = name;
                outcome.framework = "googletest";
                outcome.passed = true;
                suite.outcomes.push_back(std::move(outcome));
            }
            pending_gtest_file.clear();
            pending_gtest_line = 0;
            pending_gtest_msg.clear();
            continue;
        }

        if (RE2::PartialMatch(line, kGTestFailRe, &name)) {
            if (matchesFilter(name, test_filter)) {
                TestCaseOutcome outcome;
                outcome.test_name = name;
                outcome.framework = "googletest";
                outcome.passed = false;
                outcome.file = pending_gtest_file;
                outcome.line = pending_gtest_line;
                outcome.failure_summary =
                    pending_gtest_msg.empty() ? "GoogleTest failure" : pending_gtest_msg;
                suite.outcomes.push_back(outcome);
                suite.failures.push_back(outcome);
            }
            pending_gtest_file.clear();
            pending_gtest_line = 0;
            pending_gtest_msg.clear();
            continue;
        }

        if (RE2::PartialMatch(line, kCTestPassRe, &name)) {
            if (matchesFilter(name, test_filter)) {
                TestCaseOutcome outcome;
                outcome.test_name = name;
                outcome.framework = "ctest";
                outcome.passed = true;
                suite.outcomes.push_back(std::move(outcome));
            }
            continue;
        }

        if (RE2::PartialMatch(line, kCTestFailRe, &name)) {
            if (matchesFilter(name, test_filter)) {
                TestCaseOutcome outcome;
                outcome.test_name = name;
                outcome.framework = "ctest";
                outcome.passed = false;
                outcome.failure_summary = "CTest target failed";
                suite.outcomes.push_back(outcome);
                suite.failures.push_back(outcome);
            }
            continue;
        }
    }

    // Deduplicate combined runner output (e.g. CTest wrapping GoogleTest/Catch2) by test_name,
    // preferring framework entries with richer file/line/failure metadata over generic "ctest".
    std::vector<TestCaseOutcome> deduped_outcomes;
    for (const auto& o : suite.outcomes) {
        auto existing =
            std::find_if(deduped_outcomes.begin(), deduped_outcomes.end(),
                         [&](const TestCaseOutcome& e) { return e.test_name == o.test_name; });
        if (existing == deduped_outcomes.end()) {
            deduped_outcomes.push_back(o);
        } else if (existing->framework == "ctest" && o.framework != "ctest") {
            *existing = o;
        }
    }
    suite.outcomes = std::move(deduped_outcomes);
    suite.failures.clear();
    suite.total_tests = static_cast<int>(suite.outcomes.size());
    for (const auto& o : suite.outcomes) {
        if (o.passed) {
            ++suite.passed_tests;
        } else {
            ++suite.failed_tests;
            suite.failures.push_back(o);
        }
    }
    return suite;
}

}  // namespace codecourt::traces
