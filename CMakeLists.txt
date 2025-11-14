cmake_minimum_required(VERSION 3.10)

project(RpgGame LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(GAME_SOURCES
    src/Player.cpp
    src/Field.cpp
    src/Hand.cpp
    src/Game.cpp
)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(game main.cpp ${GAME_SOURCES})

