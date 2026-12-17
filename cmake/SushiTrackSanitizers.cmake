# SushiTrackSanitizers.cmake
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Instruments the project's own targets with the sanitizer SUSHITRACK_SANITIZE names, which
# `st build --sanitize` sets; docs/architecture/BUILD_SYSTEM.md gives the reasons.

set(SUSHITRACK_SANITIZE "" CACHE STRING
    "Sanitizer build: empty, address (ASan and UBSan) or thread (TSan)")
set_property(CACHE SUSHITRACK_SANITIZE PROPERTY STRINGS "" address thread)

set(_sushitrack_mapped_sanitize "")
if(SUSHITRACK_SANITIZE STREQUAL "address")
    set(_sushitrack_mapped_sanitize "address,undefined")
elseif(SUSHITRACK_SANITIZE STREQUAL "thread")
    set(_sushitrack_mapped_sanitize "thread")
elseif(NOT SUSHITRACK_SANITIZE STREQUAL "")
    message(FATAL_ERROR
        "SUSHITRACK_SANITIZE is '${SUSHITRACK_SANITIZE}'; it must be empty, address or thread")
endif()

if(_sushitrack_mapped_sanitize AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    message(FATAL_ERROR
        "SUSHITRACK_SANITIZE=${SUSHITRACK_SANITIZE} needs GCC or Clang; the compiler is "
        "${CMAKE_CXX_COMPILER_ID}")
endif()

set(SUSHITRACK_CORE_SANITIZE "${_sushitrack_mapped_sanitize}" CACHE INTERNAL "" FORCE)
sushi_sanitizers(sushitrack OPTION SUSHITRACK_CORE_SANITIZE)

# Compiles and links <target> with the sanitizer flags, when a sanitizer is set.
function(sushitrack_apply_sanitizers target)
    target_link_libraries(${target} PRIVATE sushitrack_sanitizers)
endfunction()
