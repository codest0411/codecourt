cmake_minimum_required(VERSION 3.25)

if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
endif()
if(NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "Embedded" CACHE STRING "")
endif()

project(
    codecourt
    VERSION 0.1.0
    DESCRIPTION "CODECOURT - Automated Software Bug Investigation Engine"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CODECOURT_BUILD_DESKTOP "Build the Qt6/QML Digital Courtroom desktop GUI" OFF)
option(CODECOURT_BUILD_TESTS "Build Catch2 unit and integration tests" ON)
option(CODECOURT_BUILD_EXAMPLES "Build sample C++ projects in examples/" OFF)
option(CODECOURT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

find_package(CLI11 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

find_package(libgit2 CONFIG QUIET)
if(TARGET libgit2::libgit2package)
    set(CODECOURT_LIBGIT2_TARGET libgit2::libgit2package)
elseif(TARGET libgit2::libgit2)
    set(CODECOURT_LIBGIT2_TARGET libgit2::libgit2)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBGIT2 REQUIRED IMPORTED_TARGET libgit2)
    set(CODECOURT_LIBGIT2_TARGET PkgConfig::LIBGIT2)
endif()

find_package(re2 CONFIG QUIET)
if(TARGET re2::re2)
    set(CODECOURT_RE2_TARGET re2::re2)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(RE2 REQUIRED IMPORTED_TARGET re2)
    set(CODECOURT_RE2_TARGET PkgConfig::RE2)
endif()

set(CODECOURT_CORE_SOURCES
    src/utilities/PlatformAbstraction.cpp
    src/utilities/Sha256.cpp
    src/utilities/Logger.cpp
    src/utilities/LocalStorage.cpp
    src/cases/CaseManager.cpp
    src/scanner/ProjectScanner.cpp
    src/ast/SourceAnalyzer.cpp
    src/git/GitHistoryAnalyzer.cpp
    src/traces/TestResultAnalyzer.cpp
    src/traces/StackTraceParser.cpp
    src/coverage/CoverageAnalyzer.cpp
    src/timeline/ExecutionTimeline.cpp
    src/graph/EvidenceGraph.cpp
    src/evidence/EvidenceCollector.cpp
    src/suspects/SuspectIdentifier.cpp
    src/ranking/EvidenceRanker.cpp
    src/reasoning/ParallelJury.cpp
    src/reasoning/BugDNA.cpp
    src/reproduction/ReproductionEngine.cpp
    src/verification/FixVerifier.cpp
    src/reports/ReportGenerator.cpp
    src/core/InvestigationEngine.cpp
)

add_library(codecourt_core STATIC ${CODECOURT_CORE_SOURCES})

target_include_directories(codecourt_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(codecourt_core
    PUBLIC
        nlohmann_json::nlohmann_json
        spdlog::spdlog
        ${CODECOURT_RE2_TARGET}
    PRIVATE
        ${CODECOURT_LIBGIT2_TARGET}
)

if(MSVC)
    target_compile_options(codecourt_core PRIVATE /W4 /utf-8 /permissive-)
    if(CODECOURT_WARNINGS_AS_ERRORS)
        target_compile_options(codecourt_core PRIVATE /WX)
    endif()
    target_compile_definitions(codecourt_core PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    target_compile_options(codecourt_core PRIVATE -Wall -Wextra -Wpedantic)
    if(CODECOURT_WARNINGS_AS_ERRORS)
        target_compile_options(codecourt_core PRIVATE -Werror)
    endif()
endif()

target_compile_definitions(codecourt_core
    PUBLIC
        CODECOURT_VERSION_STRING="${PROJECT_VERSION}"
        CODECOURT_SCHEMA_VERSION="1.0.0"
)

add_subdirectory(apps/cli)

if(CODECOURT_BUILD_DESKTOP)
    message(STATUS "CODECOURT_BUILD_DESKTOP=ON: Desktop GUI target is planned for Phase 8.")
endif()

if(CODECOURT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
