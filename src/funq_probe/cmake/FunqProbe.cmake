# FunqProbe.cmake - funq 探针的 CMake 集成
#
# 提供：
#   funq_probe_resolve_python(<out_var>)   选一个能跑探针的 Python 解释器
#   funq_add_probe(NAME ... PORT ... PROBE ... LAUNCHER ...)
#   funq_probe_copy_runtime(TARGET ... PROBE_SCRIPTS_DIR ... ALIAS_FILE ...)
#
# 路径约定：本文件位于 <repo>/src/funq_probe/cmake；Python 辅助包在
# <repo>/src/funq_kit（Python 包本体）；第三方 funq 客户端在 <repo>/3rdparty/funq-master。

get_filename_component(FUNQ_PROBE_LIB_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
get_filename_component(FUNQ_PROBE_SRC_DIR "${FUNQ_PROBE_LIB_DIR}/.." ABSOLUTE)
get_filename_component(FUNQ_PROBE_REPO_DIR "${FUNQ_PROBE_SRC_DIR}/.." ABSOLUTE)
set(FUNQ_PROBE_PYTHON_DIR "${FUNQ_PROBE_SRC_DIR}/funq_kit" CACHE INTERNAL "" FORCE)
set(FUNQ_PROBE_CLIENT_DIR "${FUNQ_PROBE_REPO_DIR}/3rdparty/funq-master/client/funq" CACHE INTERNAL "")

# 优先 3rdparty 自带的 embed 版：按目标架构选 win32 / amd64；都没有才退回
# 系统 Python。Windows 自带的 embed 版是 PE 文件，非 Windows 一律用系统 Python。
function(funq_probe_resolve_python out_var)
    set(_python "")
    if(WIN32)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(_bundled "${FUNQ_PROBE_REPO_DIR}/3rdparty/python-3.8.8-embed-amd64/python.exe")
        else()
            set(_bundled "${FUNQ_PROBE_REPO_DIR}/3rdparty/python-3.8.8-embed-win32/python.exe")
        endif()
        if(EXISTS "${_bundled}")
            set(_python "${_bundled}")
        endif()
    endif()
    if(NOT _python)
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            set(_python "${Python3_EXECUTABLE}")
        endif()
    endif()

    set(${out_var} "${_python}" PARENT_SCOPE)
endfunction()

# 注册一条 funq 探针测试：统一加 --build/--port/--skip-if-running/
# --stop-after-probe，已运行实例以 77 退出由 ctest 记为 SKIP
function(funq_add_probe)
    cmake_parse_arguments(FP "" "NAME;PORT;PROBE;LAUNCHER;TIMEOUT;BUILD_DIR" "" ${ARGN})
    if(NOT FP_NAME OR NOT FP_PORT OR NOT FP_PROBE OR NOT FP_LAUNCHER)
        message(FATAL_ERROR "funq_add_probe 需要 NAME、PORT、PROBE、LAUNCHER")
    endif()
    if(NOT FP_TIMEOUT)
        set(FP_TIMEOUT 60)
    endif()
    if(NOT FP_BUILD_DIR)
        set(FP_BUILD_DIR "${CMAKE_BINARY_DIR}")
    endif()

    funq_probe_resolve_python(_python)
    if(NOT _python)
        return()
    endif()

    add_test(NAME ${FP_NAME}
        COMMAND "${_python}"
                "${FP_LAUNCHER}"
                --build "${FP_BUILD_DIR}"
                --port ${FP_PORT}
                --skip-if-running
                --stop-after-probe
                --probe "${FP_PROBE}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(${FP_NAME} PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT ${FP_TIMEOUT}
        LABELS "funq")
endfunction()

# 把探针运行需要的 Python 包、funq 客户端、探针脚本和别名表拷到 exe 旁的 funq/
function(funq_probe_copy_runtime)
    cmake_parse_arguments(FP "" "TARGET;PROBE_SCRIPTS_DIR;ALIAS_FILE" "" ${ARGN})
    if(NOT FP_TARGET OR NOT FP_PROBE_SCRIPTS_DIR OR NOT FP_ALIAS_FILE)
        message(FATAL_ERROR "funq_probe_copy_runtime 需要 TARGET、PROBE_SCRIPTS_DIR、ALIAS_FILE")
    endif()

    add_custom_command(TARGET ${FP_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${FP_PROBE_SCRIPTS_DIR}"
            "$<TARGET_FILE_DIR:${FP_TARGET}>/funq"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${FUNQ_PROBE_PYTHON_DIR}"
            "$<TARGET_FILE_DIR:${FP_TARGET}>/funq/funq_kit"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${FUNQ_PROBE_CLIENT_DIR}"
            "$<TARGET_FILE_DIR:${FP_TARGET}>/funq/funq"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FP_ALIAS_FILE}"
            "$<TARGET_FILE_DIR:${FP_TARGET}>/funq/funq_target.alias"
        COMMENT "复制 funq 探针运行环境到 exe 旁的 funq/")
endfunction()
