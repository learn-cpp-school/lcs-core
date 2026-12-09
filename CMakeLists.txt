# Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
#
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 
cmake_minimum_required(VERSION 3.20)
project (lcs-core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED On)

add_compile_options(
    -Wall
    -Wextra
    -Werror=unused-variable
    -Wno-switch
)

add_subdirectory(src/abstraction)
add_subdirectory(src/data)
add_subdirectory(src/event)
add_subdirectory(src/package)
add_subdirectory(src/plugin)
add_subdirectory(src/settings)
add_subdirectory(src/toolchain)

add_library(${PROJECT_NAME} STATIC
    src/core.cpp
)

target_include_directories(${PROJECT_NAME}
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_link_libraries(${PROJECT_NAME} PRIVATE 
    abstraction
    data
    event
    package
    plugin
    settings
    toolchain
)