# Project LUMEN - host-native tests.
#
# Host-only by design. These tests prove the platform-independent logic, which
# is a necessary but NOT a sufficient condition for M0: nothing here says
# anything about how the RP2350 behaves. See docs/milestones/M0.md, "What the
# host tests do and do not establish".

add_executable(lumen_tests
    lumen_test_main.cpp
    test_anim_phase.cpp
    test_asset_image.cpp
    test_calendar.cpp
    test_checksum.cpp
    test_color.cpp
    test_command.cpp
    test_diag_sequence.cpp
    test_character_walk.cpp
    test_dirty.cpp
    test_geometry.cpp
    test_patterns.cpp
    test_pcf85063.cpp
    test_raster.cpp
    test_scanout_timing.cpp
    test_moving_object.cpp
    test_perspective.cpp
    test_scene.cpp
    test_scene_compositor.cpp
    test_stats.cpp
    test_staged_update.cpp
    test_still_patterns.cpp
    test_still_scene.cpp
    test_storage.cpp
)

target_link_libraries(lumen_tests PRIVATE lumen_engine)
target_include_directories(lumen_tests PRIVATE ${CMAKE_CURRENT_LIST_DIR})

set_target_properties(lumen_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

lumen_apply_test_warnings(lumen_tests)
lumen_apply_host_sanitizers(lumen_tests)

add_test(NAME lumen_tests COMMAND lumen_tests)
