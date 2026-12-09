# Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
#
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

add_library(plugin STATIC
    observer_thread.cpp
    plugin_factory.cpp
)
target_include_directories(plugin PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(plugin PRIVATE lcs-core)