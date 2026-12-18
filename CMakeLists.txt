cmake_minimum_required(VERSION 3.16)
project(LayoutFix VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /O2 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O3)
endif()

include_directories(include)

add_executable(layoutfix
    src/main.cpp
    src/evaluation.cpp
    src/utf8_utils.cpp
    src/layout_mapper.cpp
    src/radix_tree.cpp
    src/bk_tree.cpp
    src/bigram_graph.cpp
    src/engine.cpp
    src/os_hook.cpp
)

if(WIN32)
    target_link_libraries(layoutfix PRIVATE user32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME layoutfix_regression COMMAND layoutfix --test)
endif()
