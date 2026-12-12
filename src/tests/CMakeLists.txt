include("${CMAKE_SOURCE_DIR}/cmake/test_helpers.cmake")

# 引导几何：纯函数，只依赖 Qt Core 的矩形类型
add_unit_test(NAME tour_geometry_test
    SOURCES
        tour_geometry_test.cpp
        "${CMAKE_SOURCE_DIR}/src/app/pages/guide/tour_geometry.cpp"
    INCLUDES
        "${CMAKE_SOURCE_DIR}/src/app"
    QT_MODULES Core)

# 俄罗斯方块模型测试：纯 C++，不依赖 Qt 控件
add_unit_test(NAME tetris_model_test
    SOURCES
        tetris_model_test.cpp
        "${CMAKE_SOURCE_DIR}/src/app/pages/tetris/tetris_model.cpp"
    INCLUDES
        "${CMAKE_SOURCE_DIR}/src/app")

# funq UI 测试：拉起应用并连内嵌服务端，全程不碰真实鼠标
# 已有实例在跑时 runner 以 77 退出，ctest 记为 SKIP。
# 解释器优先用 3rdparty 自带的 embed Python，按目标架构选：
# 32 位 Windows 只能跑 32 位程序，x86 构建配 win32 解释器；
# 64 位构建配 amd64（32 位宿主也装不了 64 位构建）。
# 都没有才退回系统 Python；都没有则不注册测试
set(FUNQ_PYTHON "")
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(_bundled_python "${CMAKE_SOURCE_DIR}/3rdparty/python-3.8.8-embed-amd64/python.exe")
else()
    set(_bundled_python "${CMAKE_SOURCE_DIR}/3rdparty/python-3.8.8-embed-win32/python.exe")
endif()
if(EXISTS "${_bundled_python}")
    set(FUNQ_PYTHON "${_bundled_python}")
    message(STATUS "funq 测试使用 3rdparty 自带的 Python")
else()
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        set(FUNQ_PYTHON "${Python3_EXECUTABLE}")
        message(STATUS "funq 测试使用系统 Python: ${Python3_EXECUTABLE}")
    endif()
endif()

if(FUNQ_PYTHON)
    add_test(NAME funq_smoke
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9021
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_smoke.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_smoke PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 120
        LABELS "funq")

    # 俄罗斯方块自动对局：固定种子，读状态算落点，全程用键盘事件驱动
    add_test(NAME funq_tetris
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9022
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_tetris.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_tetris PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 120
        LABELS "funq")

    # 引导页：点开始、逐步推进、结束后遮罩隐藏
    add_test(NAME funq_guide
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9023
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_guide.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_guide PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 60
        LABELS "funq")

    # 引导桥接：外部脚本按路径/objectName 高亮任意控件
    add_test(NAME funq_guide_bridge
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9026
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_guide_bridge.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_guide_bridge PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 60
        LABELS "funq")

    # 控件工具箱：开关、按钮、下拉各操作一次
    add_test(NAME funq_toolbox
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9024
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_toolbox.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_toolbox PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 60
        LABELS "funq")

    # Toast 浮层：出现、文案、自动消失
    add_test(NAME funq_toast
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9025
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_toast.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_toast PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 60
        LABELS "funq")
else()
    message(STATUS "未找到 Python 解释器，跳过 funq UI 测试")
endif()
