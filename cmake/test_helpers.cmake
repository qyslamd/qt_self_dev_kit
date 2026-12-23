# test_helpers.cmake - 单元测试公共配置与 add_unit_test()
#
# 由 tests/unit/CMakeLists.txt 引入；各测试目录直接用 add_unit_test(...)。
# 与 eph205 的同名文件思路一致：统一输出目录、gtest 链接、C++ 标准、
# Qt 运行环境变量与 CTest 注册。Qt 测试的环境变量只在 Windows 注入。

# ============== Qt 测试运行环境 ==============
# 单元测试直接跑 exe，Windows 上需要 Qt 的 DLL 与插件目录。
# PATH 里带分号，不能直接塞进 ENVIRONMENT（CTest 会把值再按分号拆开），
# CMake 3.22 起用 ENVIRONMENT_MODIFICATION 的 path_list_prepend 最稳。
set(TEST_ENV_QT "")
set(TEST_ENV_MOD_QT "")
if(WIN32)
    get_target_property(_qt_qmake Qt5::qmake IMPORTED_LOCATION)
    if(_qt_qmake)
        get_filename_component(QT_BIN_DIR "${_qt_qmake}" DIRECTORY)
        get_filename_component(QT_ROOT_DIR "${QT_BIN_DIR}/.." ABSOLUTE)
        set(TEST_ENV_QT "QT_PLUGIN_PATH=${QT_ROOT_DIR}/plugins")
        if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.22)
            set(TEST_ENV_MOD_QT "PATH=path_list_prepend:${QT_BIN_DIR}")
        endif()
    endif()
endif()

# 共享库产物在 bin/，测试程序在 tests/，Windows 需要把 bin/ 放进 PATH
set(TEST_ENV_MOD_BIN "")
if(WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.22)
    set(TEST_ENV_MOD_BIN "PATH=path_list_prepend:${CMAKE_BINARY_DIR}/bin")
endif()

# ============== 全局测试配置 ==============
# 公共头文件路径：gtest 的 CMake 目标本身会带 INTERFACE 路径，
# 这里显式列出，方便测试直接用 #include <gtest/gtest.h>
set(TEST_COMMON_INCLUDES
    "${CMAKE_SOURCE_DIR}/3rdparty/googletest-1.17.0/googletest/include"
    "${CMAKE_SOURCE_DIR}/3rdparty/googletest-1.17.0/googlemock/include"
)
# 测试产物独立目录，不混进 bin/
set(TEST_OUTPUT_DIR "${CMAKE_BINARY_DIR}/tests")
# 默认超时，死循环时 CTest 会杀进程
set(TEST_DEFAULT_TIMEOUT 10 CACHE STRING "单元测试默认超时（秒）")

# ============== add_unit_test ==============
# 参数：
#   NAME [必填]            测试目标名
#   SOURCES [必填]         源文件
#   LIBS [选填]            额外链接库
#   INCLUDES [选填]        额外头文件路径
#   QT_MODULES [选填]      依赖的 Qt 模块（Core Widgets ... 自动加 Qt5:: 前缀）
#   LABELS [选填]          CTest 标签
#   ENV [选填]             额外环境变量（"KEY=VALUE" 形式，可多条）
#   TIMEOUT [选填]         单个测试超时，默认 TEST_DEFAULT_TIMEOUT
#   NO_GTEST_MAIN [选填]   不链接 gtest_main（测试自己提供 main）
#
# 例：
#   add_unit_test(NAME tetris_model_test
#       SOURCES tetris_model_test.cpp ${CMAKE_SOURCE_DIR}/app/qsdk_gallery/pages/tetris/tetris_model.cpp
#       INCLUDES ${CMAKE_SOURCE_DIR}/app/qsdk_gallery)
macro(add_unit_test)
    cmake_parse_arguments(ETEST "NO_GTEST_MAIN" "NAME;TIMEOUT"
        "SOURCES;LIBS;INCLUDES;QT_MODULES;LABELS;ENV" ${ARGN})

    if(NOT ETEST_NAME OR NOT ETEST_SOURCES)
        message(FATAL_ERROR "add_unit_test 需要 NAME 与 SOURCES")
    endif()

    add_executable(${ETEST_NAME} ${ETEST_SOURCES})

    set_target_properties(${ETEST_NAME} PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS ON
        RUNTIME_OUTPUT_DIRECTORY "${TEST_OUTPUT_DIR}"
    )

    if(ETEST_QT_MODULES)
        set_target_properties(${ETEST_NAME} PROPERTIES AUTOMOC ON)
        list(TRANSFORM ETEST_QT_MODULES PREPEND "Qt5::")
        list(APPEND ETEST_LIBS ${ETEST_QT_MODULES})
    endif()

    target_include_directories(${ETEST_NAME} PRIVATE
        ${TEST_COMMON_INCLUDES} ${ETEST_INCLUDES})

    if(ETEST_NO_GTEST_MAIN)
        target_link_libraries(${ETEST_NAME} PRIVATE gtest gmock ${ETEST_LIBS})
    else()
        target_link_libraries(${ETEST_NAME} PRIVATE gtest gtest_main gmock ${ETEST_LIBS})
    endif()

    if(MSVC)
        target_compile_options(${ETEST_NAME} PRIVATE /W4 /WX- /EHsc /utf-8)
        target_compile_definitions(${ETEST_NAME} PRIVATE
            UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
    endif()

    add_test(NAME ${ETEST_NAME} COMMAND ${ETEST_NAME}
        WORKING_DIRECTORY "${TEST_OUTPUT_DIR}")

    if(NOT ETEST_TIMEOUT)
        set(ETEST_TIMEOUT "${TEST_DEFAULT_TIMEOUT}")
    endif()
    set_tests_properties(${ETEST_NAME} PROPERTIES
        TIMEOUT ${ETEST_TIMEOUT}
        LABELS "${ETEST_LABELS}")
    set(_test_env ${TEST_ENV_QT} ${ETEST_ENV})
    if(_test_env)
        set_tests_properties(${ETEST_NAME} PROPERTIES ENVIRONMENT "${_test_env}")
    endif()
    set(_test_mod ${TEST_ENV_MOD_BIN} ${TEST_ENV_MOD_QT})
    if(_test_mod)
        set_tests_properties(${ETEST_NAME} PROPERTIES
            ENVIRONMENT_MODIFICATION "${_test_mod}")
    endif()
endmacro()
