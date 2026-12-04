# Project LUMEN - the platform-independent engine.
#
# Every source here must compile for both the host and the RP2350: no Pico SDK
# includes, no <iostream>, no exceptions, no dynamic allocation. That constraint
# is what lets the host-native tests exercise the same code that runs on the
# board (see docs/architecture/ARCHITECTURE.md, "Two-tier source layout").

add_library(lumen_engine STATIC
    src/anim_phase.cpp
    src/asset_image.cpp
    src/calendar.cpp
    src/checksum.cpp
    src/color.cpp
    src/command.cpp
    src/diag_sequence.cpp
    src/character_walk.cpp
    src/dirty.cpp
    src/moving_object.cpp
    src/perspective.cpp
    src/scene_compositor.cpp
    src/font.cpp
    src/geometry.cpp
    src/patterns.cpp
    src/pcf85063_codec.cpp
    src/raster.cpp
    src/scene.cpp
    src/staged_update.cpp
    src/stats.cpp
    src/still_patterns.cpp
    src/still_scene.cpp
    src/storage.cpp
)

target_include_directories(lumen_engine PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/include
)

target_compile_features(lumen_engine PUBLIC cxx_std_17)

set_target_properties(lumen_engine PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

lumen_apply_warnings(lumen_engine)
