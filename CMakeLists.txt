cmake_minimum_required(VERSION 3.20)
project(checkmate LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(checkmate src/main.cpp)
target_include_directories(checkmate PRIVATE include)
