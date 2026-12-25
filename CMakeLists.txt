cmake_minimum_required(VERSION 3.21)

message(STATUS "CMake ${CMAKE_VERSION} / generator ${CMAKE_GENERATOR}")

#===============================================================================
# 项目
#===============================================================================

project(qt_self_dev_kit
    VERSION 0.1.0
    LANGUAGES C CXX)

#===============================================================================
# 全局构建设置 —— 必须在第一个 target 之前
#===============================================================================

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Linux 下 qt_self_dev_kit 是共享库，第三方静态库会被整库链进去；
# 统一开 PIC，避免第三方静态库（spdlog、material_color_utilities 等）缺 -fPIC 链接失败
if(NOT MSVC)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

# 单配置生成器必须显式给构建类型
get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT _multi_config AND NOT CMAKE_BUILD_TYPE)
    message(FATAL_ERROR "缺少 -DCMAKE_BUILD_TYPE；请用 build.bat <arch> <type>")
endif()

# 产物统一到 bin / lib
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

if(MSVC)
    # /utf-8 只给 C/C++：MASM 不认它
    add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>")
    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)
    # 统一 /MD，与 Qt 官方二进制一致
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

    # 非英文 VS：CMake 对 /showIncludes 前缀的自动探测会把中文按 ANSI 存成乱码，
    # 与 cl 实际输出对不上——头文件依赖全丢，构建时还会把每个头文件当输出刷屏。
    # 探测值不是 ASCII（说明被本地化了）时，钉成 UTF-8 原文；英文 VS 不受影响。
    if(CMAKE_CL_SHOWINCLUDES_PREFIX MATCHES "[^ -~]")
        set(CMAKE_CL_SHOWINCLUDES_PREFIX "注意: 包含文件: ")
    endif()
endif()

#===============================================================================
# clangd
#===============================================================================

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CLANGD_COMPILE_COMMANDS_DIR "${CMAKE_BINARY_DIR}")
file(TO_CMAKE_PATH "${CLANGD_COMPILE_COMMANDS_DIR}" CLANGD_COMPILE_COMMANDS_DIR)
configure_file(
    "${CMAKE_SOURCE_DIR}/cmake/template/.clangd.in"
    "${CMAKE_SOURCE_DIR}/.clangd"
    @ONLY)

#===============================================================================
# cleanup.bat —— 一键清理工作区（生成到仓库根，不入库）
#===============================================================================

# 删除所有被 .gitignore 忽略的生成物：build/、3rdparty 解压目录、dist/、temp/ 等。
# 清单就是 .gitignore 本身（git clean -fdX），不用另维护；归档与补丁被 git 管理、
# local.cmake 显式排除、未 add 的新文件不属于忽略项，三者都保留。
# 脚本末尾自删，下次 configure 再生成；带 /y 跳过确认
if(WIN32)
    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/template/cleanup.bat.in"
        "${CMAKE_SOURCE_DIR}/cleanup.bat"
        @ONLY)
endif()

#===============================================================================
# 本机私有配置（可选，不入库）
#===============================================================================

# local.cmake 存本机路径（Qt 安装位置），不入库。缺失时按模板生成一份再报错：
# 路径必须由人确认，不能让构建带着猜的路径继续跑。Linux 用系统 Qt，不读它。
if(WIN32)
    if(EXISTS "${CMAKE_SOURCE_DIR}/local.cmake")
        include("${CMAKE_SOURCE_DIR}/local.cmake")
        message(STATUS "Loaded variables from local.cmake")
    else()
        set(PATH_FOR_QT_INSTALLATION_X64 "D:/Qt22/5.15.2/msvc2019_64")
        set(PATH_FOR_QT_INSTALLATION_X86 "D:/Qt22/5.15.2/msvc2019")
        configure_file(
            "${CMAKE_SOURCE_DIR}/cmake/template/local.cmake.in"
            "${CMAKE_SOURCE_DIR}/local.cmake"
            @ONLY)
        message(FATAL_ERROR "已按模板生成 local.cmake；请确认 x64 / x86 的 Qt 路径后重新运行 CMake。")
    endif()
endif()

find_package(Qt5 COMPONENTS Widgets Svg PrintSupport Network Test CONFIG REQUIRED)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)


#===============================================================================
# 构建辅助模块
#===============================================================================

# configure_run_script()：生成 bin/run_app.bat，需在 add_subdirectory(src) 之前
include("${CMAKE_SOURCE_DIR}/cmake/run_app.cmake")

#===============================================================================
# 第三方依赖：解压 → 打补丁 → add_subdirectory
#===============================================================================

include("${CMAKE_SOURCE_DIR}/cmake/extract_dependencies.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/patch_dependencies.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/material_color_utilities.cmake")

#===============================================================================
# spdlog —— 日志核心依赖（静态库；仅 qt_self_dev_kit 私有链接）
#===============================================================================

set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "不编 spdlog 示例" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "不编 spdlog 测试" FORCE)
set(SPDLOG_BUILD_BENCH OFF CACHE BOOL "不编 spdlog 基准" FORCE)
set(SPDLOG_BUILD_SHARED OFF CACHE BOOL "spdlog 编成静态库" FORCE)
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/3rdparty/spdlog-1.17.0"
    "${CMAKE_BINARY_DIR}/3rdparty/spdlog")

#===============================================================================
# QWindowKit —— 无边框窗口（静态库，构建期依赖 qmsetup）
#===============================================================================

# 钉死 Qt5：qmsetup 的 qm_find_qt 只在 QT_VERSION_MAJOR 未定义时才做版本无关
# 查找，那个查找认 QT_DIR，与 local.cmake 只给 Qt5_DIR 的写法对不上
set(QT_VERSION_MAJOR 5)

#===============================================================================
# Markdown 渲染依赖：qlitemd core SDK + litehtml/qlitehtml
#===============================================================================

if(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(QLITEMD_CORE_PLATFORM "win-x64")
    else()
        set(QLITEMD_CORE_PLATFORM "win-x86")
    endif()
else()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
        set(QLITEMD_CORE_PLATFORM "linux-arm64")
    else()
        set(QLITEMD_CORE_PLATFORM "linux-x64")
    endif()
endif()

set(QLITEMD_CORE_SDK_ROOT
    "${CMAKE_SOURCE_DIR}/3rdparty/qlitemd-0.9.2-core-sdk/${QLITEMD_CORE_PLATFORM}")
if(NOT EXISTS "${QLITEMD_CORE_SDK_ROOT}/lib/cmake/qlitemd/qlitemdConfig.cmake")
    message(FATAL_ERROR
        "qlitemd core SDK 未找到：${QLITEMD_CORE_SDK_ROOT}")
endif()
list(APPEND CMAKE_PREFIX_PATH "${QLITEMD_CORE_SDK_ROOT}")
find_package(qlitemd CONFIG REQUIRED)

set(LITEHTML_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(CMAKE_SKIP_INSTALL_RULES TRUE)
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/3rdparty/litehtml-0.10"
    "${CMAKE_BINARY_DIR}/3rdparty/litehtml")
target_include_directories(litehtml SYSTEM INTERFACE
    "${CMAKE_SOURCE_DIR}/3rdparty/litehtml-0.10/include"
    "${CMAKE_SOURCE_DIR}/3rdparty/litehtml-0.10/src")
set(QLITEHTML_LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/3rdparty/qlitehtml-180e3eb/src"
    "${CMAKE_BINARY_DIR}/3rdparty/qlitehtml")
unset(CMAKE_SKIP_INSTALL_RULES)
set_target_properties(qlitehtml PROPERTIES AUTOMOC ON)

set(QWINDOWKIT_BUILD_STATIC ON CACHE BOOL "把 QWindowKit 编成静态库" FORCE)
set(QWINDOWKIT_BUILD_WIDGETS ON CACHE BOOL "编 QWindowKit 的 widgets 模块" FORCE)
set(QWINDOWKIT_BUILD_QUICK OFF CACHE BOOL "不编 quick 模块" FORCE)
set(QWINDOWKIT_BUILD_EXAMPLES OFF CACHE BOOL "不编 QWindowKit 示例" FORCE)
set(QWINDOWKIT_BUILD_DOCUMENTATIONS OFF CACHE BOOL "不生成文档" FORCE)
set(QWINDOWKIT_INSTALL OFF CACHE BOOL "不安装 QWindowKit" FORCE)
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/3rdparty/qwindowkit-1.5.0"
    "${CMAKE_BINARY_DIR}/3rdparty/qwindowkit")

if(NOT TARGET QWindowKit::Widgets)
    message(FATAL_ERROR
        "QWindowKit::Widgets 目标不存在；请检查 3rdparty 归档与补丁是否就位")
endif()

#===============================================================================
# SARibbon —— 第二种窗口壳（静态库，静态链接进 qt_self_dev_kit）
#===============================================================================

# 必须在 add_subdirectory 前设置：上游用 option()，不会覆盖已有缓存
set(SARIBBON_BUILD_STATIC_LIBS ON CACHE BOOL "SARibbon 编成静态库" FORCE)
set(SARIBBON_BUILD_EXAMPLES OFF CACHE BOOL "不编 SARibbon 示例" FORCE)
set(SARIBBON_INSTALL_IN_CURRENT_DIR OFF CACHE BOOL "不安装 SARibbon" FORCE)
set(SARIBBON_ENABLE_SNAPLAYOUT ON CACHE BOOL "启用 Win11 snap layout" FORCE)
if(TARGET QWindowKit::Widgets)
    set(SARIBBON_USE_FRAMELESS_LIB ON CACHE BOOL "使用 QWindowKit 无边框集成" FORCE)
else()
    set(SARIBBON_USE_FRAMELESS_LIB OFF CACHE BOOL "使用 QWindowKit 无边框集成" FORCE)
    message(WARNING "QWindowKit::Widgets 不存在，SARibbon 无边框集成关闭")
endif()
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/3rdparty/SARibbon-2.11.0"
    "${CMAKE_BINARY_DIR}/3rdparty/SARibbon-2.11.0")

#===============================================================================
# 单元测试库与内嵌 UI 测试服务端
#===============================================================================

add_subdirectory("${CMAKE_SOURCE_DIR}/3rdparty/googletest-1.17.0")

#===============================================================================
# 本仓
#===============================================================================

# BUILD_TESTING 选项与 enable_testing()；C++ 单测在 tests/unit，UI 探针在 tests/ui
include(CTest)

add_subdirectory(src)
add_subdirectory(app)
if(BUILD_TESTING)
    add_subdirectory(tests/unit)
endif()
