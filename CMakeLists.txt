cmake_minimum_required(VERSION 3.15)

project(space_invaders C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(raylib REQUIRED)

add_library(invaders_game STATIC
    src/player.c
    src/enemy.c
    src/bullet.c
    src/game.c
    src/sprites.c
    src/boss.c
    src/enemy_bullet.c
    src/bonus_ship.c
    src/shields.c
)
target_include_directories(invaders_game PUBLIC src)
target_link_libraries(invaders_game PUBLIC raylib)
if(UNIX)
    target_link_libraries(invaders_game PRIVATE m)
endif()

add_executable(${PROJECT_NAME}
    src/main.c
    src/controller.c
    src/render.c
    src/audio_system.c
    src/high_score.c
)
target_link_libraries(${PROJECT_NAME} PRIVATE invaders_game)

# Keep the sounds beside the executable for single- and multi-config generators.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    VERBATIM
)

include(CTest)
if(BUILD_TESTING)
    add_executable(game_tests tests/game_tests.c)
    target_link_libraries(game_tests PRIVATE invaders_game)
    add_test(NAME game_rules COMMAND game_tests)
endif()
