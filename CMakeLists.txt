# Copyright 2026 Evan Yi
# Licensed under the Apache License, Version 2.0 (see LICENSE).
#
# Host-only build. The 29 framework translation units under src/ and inc/ are
# NOT compiled here: 27 of 29 include <nuttx/config.h>, and all 29 require
# NuttX and generated configuration headers not bundled in this workspace.
# See docs/BUILD-NOTES.md.

cmake_minimum_required(VERSION 3.20)
project(haloos_rt VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

# Portable units: the extracted implementations plus the assertion harness.
find_package(Threads REQUIRED)

add_library(hk_core STATIC
  host/src/hk_check.c
  host/src/hk_list_check.c
  host/src/hk_status.c
  host/src/hk_status_check.c
  host/src/hk_upstream_check.c
  host/src/hk_atomic_port.c
  host/src/hk_atomic_check.c
  host/src/hk_container_check.c
  host/src/hk_arith_check.c
  host/src/hk_mempool_check.c
)
target_link_libraries(hk_core PUBLIC Threads::Threads)
# The framework headers are included by base name, so every directory that
# holds one has to be on the path.
file(GLOB HK_IMPORTED_INCLUDE_DIRS LIST_DIRECTORIES true
  ${CMAKE_CURRENT_SOURCE_DIR}/inc
  ${CMAKE_CURRENT_SOURCE_DIR}/inc/*)

target_include_directories(hk_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/host/include
  ${CMAKE_CURRENT_SOURCE_DIR}/host/hostshim
  ${HK_IMPORTED_INCLUDE_DIRS}
)

add_executable(hk_host_selftest host/src/hk_host_main.c)
target_link_libraries(hk_host_selftest PRIVATE hk_core)

foreach(tgt hk_core hk_host_selftest)
  target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic -Werror)
endforeach()

enable_testing()
add_test(NAME host_selftest COMMAND hk_host_selftest)

# Section accounting for docs/flash-budget.md. Run: cmake --build --preset host --target size
find_program(HK_SIZE_TOOL NAMES size llvm-size)
if(HK_SIZE_TOOL)
  # macOS size(1) prints Mach-O segments by default; -m adds the per-section
  # breakdown (__text / __data / __bss) that docs/flash-budget.md quotes.
  add_custom_target(size
    COMMAND ${HK_SIZE_TOOL} -m $<TARGET_FILE:hk_host_selftest>
    COMMAND ${HK_SIZE_TOOL} -m $<TARGET_FILE:hk_core>
    COMMENT "text/data/bss per host artefact"
    VERBATIM
  )
else()
  add_custom_target(size COMMAND ${CMAKE_COMMAND} -E echo "no size(1) on PATH")
endif()
