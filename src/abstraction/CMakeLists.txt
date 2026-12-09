# Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
#
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

add_library(abstraction STATIC
    abstraction_factory.cpp
    common_abstraction.cpp
)

if(WIN32)
    target_sources(abstraction PRIVATE windows_abstraction.cpp)
    target_link_libraries(abstraction PRIVATE Shell32 User32 winhttp bcrypt)
elseif(APPLE)
    target_sources(abstraction PRIVATE macos_abstraction.cpp)
    find_library(SECURITY_FRAMEWORK Security REQUIRED)
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
    target_link_libraries(abstraction PRIVATE ${SECURITY_FRAMEWORK} ${COREFOUNDATION_FRAMEWORK})
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(abstraction PRIVATE linux_abstraction.cpp)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

target_include_directories(abstraction PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)