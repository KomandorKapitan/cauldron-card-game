cmake_minimum_required(VERSION 3.16)
project(cauldron-card-game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(cauldron main.cpp)

if(MSVC)
    target_compile_options(cauldron PRIVATE /W4)
else()
    target_compile_options(cauldron PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

# Each test feeds tests/<name>.in to the program and compares its output
# with tests/<name>.expected.
foreach(test_name
        three_players_two_colours
        five_players_six_colours
        single_player
        no_green_cards)
    add_test(
        NAME ${test_name}
        COMMAND ${CMAKE_COMMAND}
            -DEXECUTABLE=$<TARGET_FILE:cauldron>
            -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/tests/${test_name}.in
            -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/${test_name}.expected
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_test.cmake)
endforeach()
