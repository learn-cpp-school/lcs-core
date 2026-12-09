# Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
#
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

add_library(data STATIC
    data_factory.cpp
)

target_include_directories(data
PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(data PRIVATE abstraction)
