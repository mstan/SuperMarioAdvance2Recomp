cmake_minimum_required(VERSION 3.20)
project(SuperMarioWorldRecomp VERSION 0.0.10 LANGUAGES C CXX)
set(GBARECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/gbarecomp" CACHE PATH "Shared engine")
include("${GBARECOMP_ROOT}/cmake/GbaGame.cmake")

set(GBARECOMP_ENABLE_PIXEL_FILTERS ON CACHE BOOL "Pixel Smoothing display mod")
set(GBARECOMP_ENABLE_HQ2X ON CACHE BOOL "HQ2x, HQ3x and HQ4x choices")
gbarecomp_add_game(SuperMarioWorldRecomp
    CONFIG game.toml DEBUG_PORT 19877 WINDOW_TITLE "SuperMarioWorldRecomp"
    SOURCES src/main.cpp src/smw_extended_view.cpp src/mods/smw_adaptive_view_plugin.cpp
        src/mods/smw_restoration_plugin.cpp)
gbarecomp_target_pixel_smoothing(SuperMarioWorldRecomp
    PACKAGE super-mario-world.enhancement.hq2x
    FEATURE hq2x
    PLUGIN super-mario-world.pixel-smoothing)
include(CTest)
if(BUILD_TESTING)
    add_executable(sma2_restoration_patch_test tests/restoration_patch_test.cpp)
    target_include_directories(sma2_restoration_patch_test PRIVATE src "${GBARECOMP_ROOT}/src/runtime")
    add_test(NAME sma2_restoration_patch COMMAND sma2_restoration_patch_test)
endif()
if(BUILD_TESTING)
    add_executable(sma2_restoration_toggle_test tests/restoration_toggle_test.cpp
        src/mods/smw_restoration_plugin.cpp
        "${GBARECOMP_ROOT}/src/gba/sha1.cpp")
    target_include_directories(sma2_restoration_toggle_test PRIVATE src
        "${GBARECOMP_ROOT}/src/runtime" "${GBARECOMP_ROOT}/src/gba")
    add_test(NAME sma2_restoration_toggles COMMAND sma2_restoration_toggle_test)
endif()
