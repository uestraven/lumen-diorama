# Project LUMEN - top-level build.
#
# One CMakeLists drives two very different builds, selected by LUMEN_TARGET:
#
#   host      - lumen_engine + lumen_tests, built with the native compiler.
#   firmware  - lumen_m0_diagnostics for the RP2350, via the Pico SDK.
#
# They are separate configurations rather than one build because the Pico SDK
# takes over the toolchain, and because a host build must stay possible on a
# machine with no ARM toolchain installed at all.
#
# Use the presets (see CMakePresets.json):
#   cmake --preset host      && cmake --build --preset host
#   cmake --preset firmware  && cmake --build --preset firmware

cmake_minimum_required(VERSION 3.20)

set(LUMEN_TARGET "host" CACHE STRING "Which LUMEN build to configure: host or firmware")
set_property(CACHE LUMEN_TARGET PROPERTY STRINGS host firmware)

if(NOT LUMEN_TARGET STREQUAL "host" AND NOT LUMEN_TARGET STREQUAL "firmware")
    message(FATAL_ERROR "LUMEN_TARGET must be 'host' or 'firmware', got '${LUMEN_TARGET}'")
endif()

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/cmake)

# --- Firmware: the SDK must be imported before project() -----------------
if(LUMEN_TARGET STREQUAL "firmware")
    # Board and platform have to be set before the SDK is initialised.
    set(PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR}/firmware/boards)
    set(PICO_BOARD lumen_rp2350_lcd_4 CACHE STRING "Board type")
    # Cortex-M33, per the engineering constraints. The RP2350's Hazard3 RISC-V
    # cores are left unused in M0; see docs/architecture/ARCHITECTURE.md.
    set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Pico platform")
    include(${CMAKE_CURRENT_LIST_DIR}/firmware/cmake/pico_sdk_import.cmake)
endif()

project(lumen
    VERSION 0.1.0
    DESCRIPTION "LUMEN - persistent pixel-art diorama firmware"
    LANGUAGES C CXX ASM
)

include(LumenWarnings)
include(LumenVersion)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LUMEN_SANITIZE "Build host targets with ASan and UBSan" OFF)

add_subdirectory(engine)

if(LUMEN_TARGET STREQUAL "host")
    enable_testing()
    add_subdirectory(tests)
    message(STATUS "LUMEN: host build (engine + tests). Sanitizers: ${LUMEN_SANITIZE}")
else()
    pico_sdk_init()
    if(PICO_SDK_VERSION_STRING VERSION_LESS "2.1.0")
        message(FATAL_ERROR
            "Pico SDK 2.1.0 or newer is required for RP2350 RGB support; found "
            "${PICO_SDK_VERSION_STRING}")
    endif()
    add_subdirectory(firmware)
    message(STATUS "LUMEN: firmware build, Pico SDK ${PICO_SDK_VERSION_STRING}, "
                   "board ${PICO_BOARD}, platform ${PICO_PLATFORM}")
endif()
