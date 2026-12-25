#===============================================================================
# 给解压出来的第三方源码打补丁
#
# 补丁集中放 3rdparty/patches/<库>/*.patch，按文件名排序依次应用。
# 库名与解压目录名不一定相同（zlib vs zlib-v1.2.11），所以映射写死在下面。
#
# 幂等：每个补丁应用成功后在目标目录留 .patch_applied_<文件名>，下次跳过。
#===============================================================================

set(PATCHES_DIR "${CMAKE_SOURCE_DIR}/3rdparty/patches")

# 格式：<库>=<解压后的目录名>
set(PATCH_TARGETS
    # QWindowKit 的源码包不带 qmsetup 子模块，补丁把它指向 3rdparty 里解开的那份
    "QWindowKit=qwindowkit-1.5.0"
    # funq：作为子工程构建、锁 Qt5、去 nose/QtQuick、修别名字符集等
    "funq=funq-master"
    # qlitehtml：按功能合并为 6 个补丁——Qt5 兼容、打印、布局与锚点、
    # 资源与图片、选择与图片点击、搜索高亮与标记
    "qlitehtml=qlitehtml-180e3eb"
    # material-color-utilities：MSVC C++17 复合字面量、M_PI、optional 与窄化转换
    "material-color-utilities=material-color-utilities-e7dd2e6"
    # SARibbon：Qt5 锁定、CMake 最低版本、QWindowKit in-tree target、去 install EXPORT、
    # 静态链接进共享库的符号导出、自定义主题路径
    "SARibbon=SARibbon-2.11.0"
)

if(NOT EXISTS "${PATCHES_DIR}")
    return()
endif()

if(NOT PATCH_TARGETS)
    return()
endif()

find_program(GIT_EXECUTABLE NAMES git)
if(NOT GIT_EXECUTABLE)
    message(FATAL_ERROR "打补丁需要 git，未在 PATH 中找到")
endif()

message(STATUS "第三方补丁：")
foreach(_item IN LISTS PATCH_TARGETS)
    string(REPLACE "=" ";" _pair "${_item}")
    list(GET _pair 0 _lib)
    list(GET _pair 1 _dir)

    set(_src "${CMAKE_SOURCE_DIR}/3rdparty/${_dir}")
    if(NOT EXISTS "${_src}")
        message(FATAL_ERROR "补丁目标不存在：${_src}")
    endif()

    file(GLOB _patches "${PATCHES_DIR}/${_lib}/*.patch")
    list(SORT _patches)

    foreach(_patch IN LISTS _patches)
        get_filename_component(_stem "${_patch}" NAME_WE)
        set(_marker "${_src}/.patch_applied_${_stem}")

        if(EXISTS "${_marker}")
            message(STATUS "  [SKIP] ${_lib}/${_stem}（已应用）")
            continue()
        endif()

        # GIT_CEILING_DIRECTORIES：不许 git 往上找到本仓的 .git
        # core.autocrlf=false：不让 CRLF 转换改变补丁内容
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E env
                    "GIT_CEILING_DIRECTORIES=${CMAKE_SOURCE_DIR}/3rdparty"
                    "${GIT_EXECUTABLE}" -c core.autocrlf=false
                    apply --ignore-whitespace -p1 "${_patch}"
            WORKING_DIRECTORY "${_src}"
            RESULT_VARIABLE _rc
            OUTPUT_VARIABLE _out
            ERROR_VARIABLE _err)

        if(NOT _rc EQUAL 0)
            message(FATAL_ERROR
                "补丁应用失败：${_lib}/${_stem}\n${_out}${_err}")
        endif()

        file(TOUCH "${_marker}")
        message(STATUS "  [OK]   ${_lib}/${_stem}")
    endforeach()
endforeach()
