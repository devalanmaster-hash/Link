cmake_minimum_required(VERSION 3.20)
project(maze_bench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MAZE_BENCH_SOURCES
    main.cpp
    linkedlist.cpp
)

function(add_maze_target target_name)
    add_executable(${target_name} ${MAZE_BENCH_SOURCES})
    target_compile_features(${target_name} PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_maze_target(maze_bench)
add_maze_target(maze_bench_nocache)
target_compile_definitions(maze_bench_nocache PRIVATE NODECACHE_DISABLE_POSITIONAL_CACHE)

add_maze_target(maze_bench_nofastpath)
target_compile_definitions(maze_bench_nofastpath PRIVATE NODECACHE_DISABLE_FASTPATH)

add_maze_target(maze_bench_sweep)
target_compile_definitions(maze_bench_sweep PRIVATE SWEEP)
