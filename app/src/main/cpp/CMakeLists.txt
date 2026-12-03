cmake_minimum_required(VERSION 3.22.1)
project(0333_native LANGUAGES CXX)

add_library(game_native SHARED native_renderer.cpp)
target_compile_features(game_native PRIVATE cxx_std_20)
target_compile_options(game_native PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(game_native PRIVATE GLESv3 log android)
