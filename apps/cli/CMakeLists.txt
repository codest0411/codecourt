add_executable(codecourt
    main.cpp
)

target_link_libraries(codecourt
    PRIVATE
        codecourt_core
        CLI11::CLI11
)

if(MSVC)
    target_compile_options(codecourt PRIVATE /W4 /utf-8 /permissive-)
    if(CODECOURT_WARNINGS_AS_ERRORS)
        target_compile_options(codecourt PRIVATE /WX)
    endif()
    target_compile_definitions(codecourt PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    target_compile_options(codecourt PRIVATE -Wall -Wextra -Wpedantic)
    if(CODECOURT_WARNINGS_AS_ERRORS)
        target_compile_options(codecourt PRIVATE -Werror)
    endif()
endif()

install(TARGETS codecourt RUNTIME DESTINATION bin)
