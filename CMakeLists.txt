cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use an out-of-source build, such as cmake --preset debug.")
endif()

project(MiniOS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(minios_cli
    src/cli/CommandParser.cpp
    src/cli/Shell.cpp
    src/process/ProcessManager.cpp
)
target_include_directories(minios_cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(MiniOS src/main.cpp)
target_link_libraries(MiniOS PRIVATE minios_cli)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(minios_cli PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(MiniOS PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(minios_cli PRIVATE /W4)
    target_compile_options(MiniOS PRIVATE /W4)
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(command_parser_tests tests/command_parser_tests.cpp)
    target_link_libraries(command_parser_tests PRIVATE minios_cli)

    add_executable(shell_tests tests/shell_tests.cpp)
    target_link_libraries(shell_tests PRIVATE minios_cli)

    add_executable(process_manager_tests tests/process_manager_tests.cpp)
    target_link_libraries(process_manager_tests PRIVATE minios_cli)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(command_parser_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(shell_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(process_manager_tests PRIVATE -Wall -Wextra -Wpedantic)
    elseif(MSVC)
        target_compile_options(command_parser_tests PRIVATE /W4)
        target_compile_options(shell_tests PRIVATE /W4)
        target_compile_options(process_manager_tests PRIVATE /W4)
    endif()

    add_test(NAME command_parser_tests COMMAND command_parser_tests)
    add_test(NAME shell_tests COMMAND shell_tests)
    add_test(NAME process_manager_tests COMMAND process_manager_tests)
    add_test(
        NAME cli_end_to_end
        COMMAND ${CMAKE_COMMAND}
            -DMINIOS_EXECUTABLE=$<TARGET_FILE:MiniOS>
            -DTEST_DATA_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/data
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_smoke.cmake
    )
endif()
