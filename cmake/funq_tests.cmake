# funq_tests.cmake - 用内嵌 funq 驱动本应用 UI 测试的 CMake 集成
#
# 提供：
#   funq_tests_resolve_python(<out_var>)   选一个能跑 UI 探针脚本的 Python 解释器
#   funq_tests_add_probe(NAME ... PORT ... PROBE ... LAUNCHER ...)
#   funq_tests_copy_runtime(TARGET ... PROBE_SCRIPTS_DIR ...)
#
# 路径约定：本文件位于 <repo>/cmake；UI 探针脚本、别名表与 Python 辅助包在
# <repo>/tests/ui（其中 funq_kit 随脚本一起拷贝）；
# 第三方 funq 客户端在 <repo>/3rdparty/funq-master。
# 测试对象是本应用界面，funq 只是驱动工具。

get_filename_component(FUNQ_TESTS_REPO_DIR
  "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(FUNQ_TESTS_CLIENT_DIR
  "${FUNQ_TESTS_REPO_DIR}/3rdparty/funq-master/client/funq" CACHE INTERNAL "")

# 优先 3rdparty 自带的 embed 版：按目标架构选 win32 / amd64；都没有才退回
# 系统 Python。Windows 自带的 embed 版是 PE 文件，非 Windows 一律用系统 Python。
function(funq_tests_resolve_python out_var)
    set(_python "")
    if(WIN32)
        set(_dir_prefix ${FUNQ_TESTS_REPO_DIR}/3rdparty)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(_bundled
              "${_dir_prefix}/python-3.8.8-embed-amd64/python.exe")
        else()
            set(_bundled
              "${_dir_prefix}/python-3.8.8-embed-win32/python.exe")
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

# 注册一条由 funq 驱动的 UI 探针测试：统一加 --build/--port/--skip-if-running/
# --stop-after-probe/--isolated-config，已运行实例以 77 退出由 ctest 记为 SKIP；
# 每次探针使用 temp/funq-config 下的独立 INI，不改用户真实配置
function(funq_tests_add_probe)
    # SLOW：额外打上 slow 标签，PR CI 用 -LE slow 跳过，nightly/手动工作流跑全量
    # KEEP_CLICK_FEEDBACK：保留外部点击反馈（仅测点击节奏的探针需要）；
    # 其它探针默认 QSDK_CLICK_FEEDBACK=0，避免每次点击等待约 100ms
    # ENV：额外传给测试进程的环境变量列表
    cmake_parse_arguments(FP
    "SLOW;KEEP_CLICK_FEEDBACK" "NAME;PORT;PROBE;LAUNCHER;TIMEOUT;BUILD_DIR" "ENV" ${ARGN})
    if(NOT FP_NAME OR NOT FP_PORT OR NOT FP_PROBE OR NOT FP_LAUNCHER)
        message(FATAL_ERROR "funq_tests_add_probe 需要 NAME、PORT、PROBE、LAUNCHER")
    endif()
    if(NOT FP_TIMEOUT)
        set(FP_TIMEOUT 60)
    endif()
    if(NOT FP_BUILD_DIR)
        set(FP_BUILD_DIR "${CMAKE_BINARY_DIR}")
    endif()

    funq_tests_resolve_python(_python)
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
                --isolated-config
                --probe "${FP_PROBE}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    if(FP_SLOW)
        set(_labels "funq;slow")
    else()
        set(_labels "funq")
    endif()
    if(FP_KEEP_CLICK_FEEDBACK)
        set(_test_env "QSDK_CLICK_FEEDBACK=1")
    else()
        set(_test_env "QSDK_CLICK_FEEDBACK=0")
    endif()
    if(FP_ENV)
        list(APPEND _test_env ${FP_ENV})
    endif()
    set_tests_properties(${FP_NAME} PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT ${FP_TIMEOUT}
        LABELS "${_labels}"
        ENVIRONMENT "${_test_env}")
endfunction()

# 把探针运行需要的脚本、funq_kit、别名表（都在 PROBE_SCRIPTS_DIR 里）
# 和第三方 funq 客户端拷到 exe 旁的 funq/
function(funq_tests_copy_runtime)
    cmake_parse_arguments(FP "" "TARGET;PROBE_SCRIPTS_DIR" "" ${ARGN})
    if(NOT FP_TARGET OR NOT FP_PROBE_SCRIPTS_DIR)
        message(FATAL_ERROR
        "funq_tests_copy_runtime 需要 TARGET、PROBE_SCRIPTS_DIR")
    endif()

    add_custom_command(TARGET ${FP_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${FP_PROBE_SCRIPTS_DIR}"
            "$<TARGET_FILE_DIR:${FP_TARGET}>/funq"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${FUNQ_TESTS_CLIENT_DIR}"
            "$<TARGET_FILE_DIR:${FP_TARGET}>/funq/funq"
        COMMENT "复制 funq 探针运行环境到 exe 旁的 funq/")
endfunction()
