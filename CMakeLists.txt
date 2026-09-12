cmake_minimum_required(VERSION 3.20)
project(checkmate LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Find system tree-sitter ---
find_library(TREE_SITTER_LIB tree-sitter REQUIRED)
find_library(TREE_SITTER_C_LIB tree-sitter-c REQUIRED)

# --- Fetch tree-sitter-java (not available as system package) ---
include(FetchContent)
FetchContent_Declare(
    tree-sitter-java
    GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter-java.git
    GIT_TAG        v0.23.5
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(tree-sitter-java)

add_library(tree-sitter-java-lib STATIC
    ${tree-sitter-java_SOURCE_DIR}/src/parser.c
)
target_include_directories(tree-sitter-java-lib PUBLIC
    ${tree-sitter-java_SOURCE_DIR}/src
)
# tree-sitter-java needs the tree-sitter headers for tree_sitter/parser.h
target_include_directories(tree-sitter-java-lib PRIVATE
    /usr/include
)

# --- Main executable ---
add_executable(checkmate
    src/main.cpp
    src/pipeline.cpp
    src/process.cpp
    src/tree_sitter.cpp
    src/checkstyle_linter.cpp
    src/checkpatch_linter.cpp
    src/fixers/java_fixers.cpp
    src/fixers/c_fixers.cpp
)

target_include_directories(checkmate PRIVATE include)
target_include_directories(checkmate PRIVATE /usr/include)

target_link_libraries(checkmate PRIVATE
    ${TREE_SITTER_LIB}
    ${TREE_SITTER_C_LIB}
    tree-sitter-java-lib
)
