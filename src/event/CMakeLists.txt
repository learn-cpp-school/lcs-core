# Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
#
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

add_library(event STATIC
    event_factory.cpp
    event_thread.cpp
    input_watcher_thread.cpp
)
target_include_directories(event PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)