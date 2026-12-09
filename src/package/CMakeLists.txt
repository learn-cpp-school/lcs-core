# Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
#
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

add_library(package STATIC
    content.cpp
    exercise.cpp
    metadata.cpp
    metadata_entry.cpp
    object.cpp
    package.cpp
    package_factory.cpp
)

target_include_directories(package
PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../deps
)

target_link_libraries(package PRIVATE abstraction toolchain)