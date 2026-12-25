#===============================================================================
# 解压 3rdparty 下的依赖归档
#
# 幂等：目标目录已存在就跳过。想重新解压，删掉那个目录即可。
# 目录名由归档名决定：zlib-v1.2.11.tar.gz  →  3rdparty/zlib-v1.2.11/
#===============================================================================

set(THIRDPARTY_DIR "${CMAKE_SOURCE_DIR}/3rdparty")

# 归档清单，按依赖顺序排列。文件名即目录名（去掉归档后缀）。
set(DEPENDENCY_ARCHIVES
    # 日志：日志核心（Qt-free）与 Qt 桥使用的 spdlog
    "spdlog-1.17.0.tar.gz"
    # 无边框窗口：QWindowKit 及其构建期依赖 qmsetup
    "qwindowkit-1.5.0.tar.gz"
    "qmsetup-4a3ff82.tar.gz"
    # 第二种窗口壳：SARibbon 功能区（静态链接进 qt_self_dev_kit）
    # 用 tar.gz 而不是 zip：tar 的 mtime 是 UTC epoch，不会因打包者时区
    # 把解压出来的源码时间顶到未来，导致 ninja 反复重配置
    "SARibbon-2.11.0.tar.gz"
    # Markdown 渲染：qlitemd core SDK 与 Qt 侧依赖
    "qlitemd-0.9.2-core-sdk.tar.gz"
    "litehtml-0.10.tar.gz"
    "qlitehtml-180e3eb.tar.gz"
    # MD3 动态配色：material-color-utilities 及其唯一构建依赖 Abseil
    "material-color-utilities-e7dd2e6.tar.gz"
    "abseil-cpp-20250127.1.tar.gz"
    # 单元测试与内嵌 UI 测试服务端
    "googletest-1.17.0.tar.gz"
    "funq-master.tar.gz"
    # funq 的客户端是 Python；自带 64/32 位 embed 运行时，按目标架构选一份，拿去就能跑测试
    "python-3.8.8-embed-amd64.zip"
    "python-3.8.8-embed-win32.zip"
)

# 解压工具：优先仓库自带的 7z.exe，其次系统 7z；tar 类归档一律用 cmake -E tar
if(EXISTS "${THIRDPARTY_DIR}/7z.exe")
    set(_7Z "${THIRDPARTY_DIR}/7z.exe")
else()
    find_program(_7Z NAMES 7z 7za)
endif()

function(scnet_extract_archive archive)
    get_filename_component(_file "${archive}" NAME)
    get_filename_component(_dir "${archive}" DIRECTORY)

    # 去掉归档后缀：zlib-v1.2.11.tar.gz → zlib-v1.2.11
    string(REGEX REPLACE "\\.(tar\\.(gz|bz2|xz)|tgz|zip|7z)$" "" _name "${_file}")
    set(_target "${_dir}/${_name}")

    if(EXISTS "${_target}")
        message(STATUS "已解压，跳过：${_name}")
        return()
    endif()

    if(NOT EXISTS "${archive}")
        message(FATAL_ERROR "归档不存在：${archive}")
    endif()

    file(MAKE_DIRECTORY "${_target}")

    get_filename_component(_ext "${_file}" EXT)
    if(_ext STREQUAL ".7z" OR _ext STREQUAL ".zip")
        if(_7Z)
            execute_process(
                COMMAND "${_7Z}" x "${archive}" -o"${_target}" -y
                RESULT_VARIABLE _rc
                OUTPUT_QUIET)
        else()
            execute_process(
                COMMAND "${CMAKE_COMMAND}" -E tar xf "${archive}"
                WORKING_DIRECTORY "${_target}"
                RESULT_VARIABLE _rc)
        endif()
    else()
        # cmake -E tar 用 libarchive：认 Windows 盘符路径，不依赖系统 tar
        # （GNU tar 会把 "D:/x.tar.gz" 当远程主机，报 Cannot connect to D:）
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E tar xf "${archive}"
            WORKING_DIRECTORY "${_target}"
            RESULT_VARIABLE _rc)
    endif()

    if(NOT _rc EQUAL 0)
        file(REMOVE_RECURSE "${_target}")
        message(FATAL_ERROR "解压失败：${archive}（返回码 ${_rc}）")
    endif()

    # 兼容两种打包方式：归档顶层若只有一个目录（带了目录前缀），把它拍平。
    # 否则"先建目录再解压"会得到 <name>/<name>/ 双层嵌套。
    file(GLOB _children RELATIVE "${_target}" "${_target}/*")
    list(LENGTH _children _n)
    if(_n EQUAL 1 AND IS_DIRECTORY "${_target}/${_children}")
        file(GLOB _inner RELATIVE "${_target}/${_children}" "${_target}/${_children}/*")
        foreach(_f IN LISTS _inner)
            file(RENAME "${_target}/${_children}/${_f}" "${_target}/${_f}")
        endforeach()
        file(REMOVE_RECURSE "${_target}/${_children}")
        message(STATUS "已拍平顶层目录：${_name}")
    endif()

    message(STATUS "解压完成：${_name}")
endfunction()

foreach(_archive IN LISTS DEPENDENCY_ARCHIVES)
    scnet_extract_archive("${THIRDPARTY_DIR}/${_archive}")
endforeach()
