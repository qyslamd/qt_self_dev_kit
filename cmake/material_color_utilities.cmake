#===============================================================================
# material-color-utilities（MD3 动态配色）及其构建依赖 Abseil
#
# material-color-utilities 固定提交 e7dd2e6b54aa20d9a820aa11598a020e04ff9aa1；
# Abseil 用 20250127.1（仍支持 VS2019 / MSVC 1920+，20260526 起要求 VS2022）。
#===============================================================================

# 作为子工程接入：不安装、不编自身测试，避免引入额外导出与测试目标
set(ABSL_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ABSL_BUILD_TEST_HELPERS OFF CACHE BOOL "" FORCE)
set(ABSL_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(ABSL_PROPAGATE_CXX_STD ON CACHE BOOL "" FORCE)
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/3rdparty/abseil-cpp-20250127.1"
    "${CMAKE_BINARY_DIR}/3rdparty/abseil")

set(MCU_ROOT "${CMAKE_SOURCE_DIR}/3rdparty/material-color-utilities-e7dd2e6")

add_library(material_color_utilities STATIC
    "${MCU_ROOT}/cpp/blend/blend.cc"
    "${MCU_ROOT}/cpp/cam/cam.cc"
    "${MCU_ROOT}/cpp/cam/hct.cc"
    "${MCU_ROOT}/cpp/cam/hct_solver.cc"
    "${MCU_ROOT}/cpp/cam/viewing_conditions.cc"
    "${MCU_ROOT}/cpp/contrast/contrast.cc"
    "${MCU_ROOT}/cpp/dislike/dislike.cc"
    "${MCU_ROOT}/cpp/dynamiccolor/dynamic_color.cc"
    "${MCU_ROOT}/cpp/dynamiccolor/dynamic_scheme.cc"
    "${MCU_ROOT}/cpp/dynamiccolor/material_dynamic_colors.cc"
    "${MCU_ROOT}/cpp/palettes/tones.cc"
    "${MCU_ROOT}/cpp/quantize/celebi.cc"
    "${MCU_ROOT}/cpp/quantize/lab.cc"
    "${MCU_ROOT}/cpp/quantize/wsmeans.cc"
    "${MCU_ROOT}/cpp/quantize/wu.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_content.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_expressive.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_fidelity.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_fruit_salad.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_monochrome.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_neutral.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_rainbow.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_tonal_spot.cc"
    "${MCU_ROOT}/cpp/scheme/scheme_vibrant.cc"
    "${MCU_ROOT}/cpp/score/score.cc"
    "${MCU_ROOT}/cpp/temperature/temperature_cache.cc"
    "${MCU_ROOT}/cpp/utils/utils.cc")

target_include_directories(material_color_utilities SYSTEM PUBLIC "${MCU_ROOT}")
target_link_libraries(material_color_utilities
    PUBLIC
        absl::strings
        absl::flat_hash_map
        absl::flat_hash_set)
