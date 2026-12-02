# Project LUMEN - M0 diagnostic firmware for the RP2350.

set(LUMEN_FIRMWARE_NAME "lumen_m0_diagnostics")

configure_file(
    ${CMAKE_CURRENT_LIST_DIR}/lumen_build_info.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/firmware/lumen_build_info.h
    @ONLY
)

add_executable(lumen_m0_diagnostics
    main.cpp
    diagnostics/bench.cpp
    diagnostics/console.cpp
    diagnostics/runner.cpp
    diagnostics/visual.cpp
    hal/backlight.cpp
    hal/i2c_bus.cpp
    hal/psram_guard.cpp
    hal/rgb_scanout.cpp
    hal/rtc.cpp
    hal/signal_tuning.cpp
    hal/st7701.cpp
    hal/sysinfo.cpp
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
