# Project LUMEN - M0 diagnostic firmware for the RP2350.

set(LUMEN_FIRMWARE_NAME "lumen_m0_diagnostics")

configure_file(
    ${CMAKE_CURRENT_LIST_DIR}/lumen_build_info.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/firmware/lumen_build_info.h
    @ONLY
)

# --- M1-A artistic candidate assets --------------------------------------
#
# Three backgrounds, converted from the art agent's PNGs by the project's own
# importer at BUILD time rather than checked in as generated files. Two reasons:
# derived artefacts in git go stale silently, and running the importer here
# means every build re-validates the artwork against the specification instead
# of trusting that someone did.
#
# The importer is dependency-free and deterministic, so this does not weaken
# reproducibility - verify_deps.sh already requires Python 3.8+.
#
# Each candidate produces its own blob, its own .incbin wrapper and its own
# generated header in its own namespace, so all three link together.
# Python is needed to run the importer. Required, not optional: the firmware
# cannot be built without the candidate assets.
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(LUMEN_ASSET_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(LUMEN_ASSET_SOURCES "")
set(LUMEN_ASSET_HEADERS "")

foreach(cand a b c)
    set(_manifest ${CMAKE_SOURCE_DIR}/assets/manifest_candidate_${cand}.json)
    set(_out ${LUMEN_ASSET_DIR}/candidate_${cand})
    set(_blob ${_out}/assets.bin)
    set(_asm ${_out}/assets_blob.S)
    set(_hdr ${_out}/assets_generated.h)

    if(NOT EXISTS ${_manifest})
        message(FATAL_ERROR
            "Missing ${_manifest}. The M1-A candidate backgrounds are required to "
            "build this firmware; see docs/art/M1A_ASSET_SPEC.md.")
    endif()

    # DEPENDS on the manifest AND the artwork, so editing either rebuilds.
    file(READ ${_manifest} _manifest_text)
    string(JSON _file_rel GET ${_manifest_text} assets 0 file)
    set(_art ${CMAKE_SOURCE_DIR}/assets/${_file_rel})

    add_custom_command(
        OUTPUT ${_blob} ${_asm} ${_hdr}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${_out}
        COMMAND ${Python3_EXECUTABLE} -I
                ${CMAKE_SOURCE_DIR}/tools/asset_import.py build ${_manifest}
                --out ${_out}
        DEPENDS ${_manifest} ${_art} ${CMAKE_SOURCE_DIR}/tools/asset_import.py
        COMMENT "Importing M1-A candidate ${cand} artwork"
        VERBATIM
    )

    # .incbin resolves its path relative to the assembler's working directory,
    # so the include path has to contain the blob's directory.
    set_source_files_properties(${_asm} PROPERTIES
        INCLUDE_DIRECTORIES ${_out}
        OBJECT_DEPENDS ${_blob}
    )

    list(APPEND LUMEN_ASSET_SOURCES ${_asm})
    list(APPEND LUMEN_ASSET_HEADERS ${_hdr})
endforeach()

add_executable(lumen_m0_diagnostics
    ${LUMEN_ASSET_SOURCES}
    main.cpp
    diagnostics/bench.cpp
    diagnostics/console.cpp
    diagnostics/diag_sprites.cpp
    diagnostics/runner.cpp
    diagnostics/scene_objects.cpp
    diagnostics/traveler.cpp
    diagnostics/visual.cpp
    hal/backlight.cpp
    hal/i2c_bus.cpp
    hal/psram_guard.cpp
    hal/rgb_scanout.cpp
    hal/rtc.cpp
    hal/signal_tuning.cpp
    hal/st7701.cpp
    hal/sysinfo.cpp
    renderer/candidates.cpp
    renderer/environment.cpp
    renderer/framebuffer.cpp
    renderer/staging.cpp
    storage/sd_backend.cpp
    storage/sd_card.cpp
)

# Includes are rooted at the repository top so that firmware sources use
# "firmware/hal/..." paths, which makes the layer each header belongs to
# obvious at the include site.
target_include_directories(lumen_m0_diagnostics PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}/generated
)

# The generated headers are not reachable through a source dependency - nothing
# includes them until candidates.cpp does - so they are attached as an explicit
# target dependency. Without this a fresh build races: the compiler can reach
# candidates.cpp before the importer has written the header it includes.
add_custom_target(lumen_m1a_assets DEPENDS ${LUMEN_ASSET_HEADERS})
add_dependencies(lumen_m0_diagnostics lumen_m1a_assets)

# Assemble the four PIO programs that synthesise the RGB interface.
pico_generate_pio_header(lumen_m0_diagnostics
    ${CMAKE_CURRENT_LIST_DIR}/hal/rgb_scanout.pio
)

target_link_libraries(lumen_m0_diagnostics PRIVATE
    lumen_engine
    pico_stdlib
    pico_unique_id
    hardware_pio
    hardware_dma
    hardware_pwm
    hardware_i2c
    hardware_spi
    hardware_clocks
    hardware_irq
    hardware_sync
)

# USB CDC for the diagnostic console; UART is left off so that the UART pins are
# not driven at all. The board's UART0 pins are broken out to a header, and
# driving them would be an unnecessary side effect.
pico_enable_stdio_usb(lumen_m0_diagnostics 1)
pico_enable_stdio_uart(lumen_m0_diagnostics 0)

# Do NOT wait for a USB host before proceeding. The brief requires the firmware
# to run its diagnostics with no terminal attached (physical test P12), and a
# non-zero connect timeout here would stall boot for that long every time.
# Core 0 stack: 4 KiB rather than the SDK's 2 KiB default.
#
# The core 0 stack lives in SCRATCH_Y, a dedicated 4 KiB non-striped SRAM bank
# that nothing else can use and that does not compete with the framebuffer in
# the main striped region. Leaving half of it unused buys nothing, while the
# deepest call path here - the consolidated `report` command, which nests
# newlib's printf under several report functions - is exactly the kind of path
# that makes a 2 KiB stack uncomfortable. This is free safety margin.
target_compile_definitions(lumen_m0_diagnostics PRIVATE
    PICO_STACK_SIZE=0x1000
    PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=0
    # Give stdout a modest line buffer so printf does not issue a USB
    # transaction per character.
    PICO_STDIO_USB_STDOUT_TIMEOUT_US=0
    # Identify the device clearly in the host's USB device list.
    PICO_USB_ENUMERATION_FIX=1
)

target_compile_features(lumen_m0_diagnostics PRIVATE cxx_std_17)

set_target_properties(lumen_m0_diagnostics PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

lumen_apply_firmware_warnings(lumen_m0_diagnostics)

# Firmware-specific code generation choices:
#   -ffunction-sections/-fdata-sections + --gc-sections keeps the image small
#     and, more usefully, keeps the linker map readable.
#   -fno-exceptions/-fno-rtti: neither is usable here and both cost flash.
target_compile_options(lumen_m0_diagnostics PRIVATE
    -ffunction-sections
    -fdata-sections
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
)
target_link_options(lumen_m0_diagnostics PRIVATE
    -Wl,--gc-sections
    # The linker map is a required M0 deliverable: it is the evidence behind
    # docs/architecture/MEMORY_BUDGET.md.
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/lumen_m0_diagnostics.map
    -Wl,--cref
    -Wl,--print-memory-usage
)

# The engine is also compiled for the target here, so it needs the same
# restrictions. lumen_engine is a separate target shared with the host build, so
# the options are applied rather than assumed.
target_compile_options(lumen_engine PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    -ffunction-sections
    -fdata-sections
)

# UF2, ELF, HEX, BIN and the dissassembly.
pico_add_extra_outputs(lumen_m0_diagnostics)

# Rename the UF2 to the artifact name the M0 brief asks for, alongside the
# SDK's own output rather than instead of it.
add_custom_command(TARGET lumen_m0_diagnostics POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE_DIR:lumen_m0_diagnostics>/lumen_m0_diagnostics.uf2
        $<TARGET_FILE_DIR:lumen_m0_diagnostics>/lumen-m0.uf2
    COMMENT "Creating release artifact lumen-m0.uf2"
)
