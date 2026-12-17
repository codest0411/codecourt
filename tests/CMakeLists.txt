find_package(Catch2 3 CONFIG REQUIRED)

add_executable(codecourt_unit_tests
    unit/Sha256Test.cpp
    unit/CaseManagerTest.cpp
    unit/EvidenceRankerTest.cpp
    unit/ParallelJuryTest.cpp
    unit/StackTraceParserTest.cpp
    unit/TestResultAnalyzerTest.cpp
    unit/AtomicStorageTest.cpp
    integration/EndToEndInvestigationTest.cpp
)

target_link_libraries(codecourt_unit_tests
    PRIVATE
        codecourt_core
        Catch2::Catch2WithMain
        ${CODECOURT_LIBGIT2_TARGET}
)

if(MSVC)
    target_compile_options(codecourt_unit_tests PRIVATE /W4 /utf-8 /permissive-)
    if(CODECOURT_WARNINGS_AS_ERRORS)
        target_compile_options(codecourt_unit_tests PRIVATE /WX)
    endif()
    target_compile_definitions(codecourt_unit_tests PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    target_compile_options(codecourt_unit_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(CODECOURT_WARNINGS_AS_ERRORS)
        target_compile_options(codecourt_unit_tests PRIVATE -Werror)
    endif()
endif()

target_compile_definitions(codecourt_unit_tests
    PRIVATE
        CODECOURT_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
        CODECOURT_CLI_PATH="$<TARGET_FILE:codecourt>"
)

include(Catch)
catch_discover_tests(codecourt_unit_tests
    DISCOVERY_MODE PRE_TEST
)
