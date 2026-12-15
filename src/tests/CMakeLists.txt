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

# 主题解析：配置值到 light/dark 的纯函数映射，只依赖 Qt Core 的 QString
add_unit_test(NAME theme_resolve_test
    SOURCES
        theme_resolve_test.cpp
    INCLUDES
        "${CMAKE_SOURCE_DIR}/src/app"
    QT_MODULES Core)

# funq UI 测试：拉起应用并连内嵌服务端，全程不碰真实鼠标
# 已有实例在跑时 runner 以 77 退出，ctest 记为 SKIP。
# 解释器由 cmake/funq_python.cmake 统一挑（优先 3rdparty 自带的 embed 版）；
# 找不到就不注册测试
include("${CMAKE_SOURCE_DIR}/cmake/funq_python.cmake")
resolve_funq_python(FUNQ_PYTHON)
if(FUNQ_PYTHON)
    message(STATUS "funq 测试使用 Python: ${FUNQ_PYTHON}")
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

    # 横幅接口：funq 直接调 AddBanner/RemoveBanner，验证排序、锚点与增长方向
    add_test(NAME funq_banner
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9027
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_banner.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_banner PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 60
        LABELS "funq")

    # 页面接口：批量 AddPage 50 个标签再逐个 RemovePage，验证规模下的标签条与关闭按钮
    add_test(NAME funq_pages
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9028
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_pages.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_pages PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 120
        LABELS "funq")

    # 俄罗斯方块自动对局：固定种子，读状态算落点，全程用键盘事件驱动。
    # 它能跑，但一局 20 块要 30 秒以上，是整套测试里最慢的一项，默认不注册。
    # 要跑就手动执行（探针与别名都还在）：
    #   python scripts/funq/funq_app.py --probe scripts/funq/probe_tetris.py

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

    # 环形菜单：全 UI 交互驱动（滑块/输入/开关/下拉/取色对话框）覆盖全部可设置属性与点击回显
    add_test(NAME funq_donut
        COMMAND "${FUNQ_PYTHON}"
                "${CMAKE_SOURCE_DIR}/scripts/funq/funq_app.py"
                --build "${CMAKE_BINARY_DIR}"
                --port 9022
                --skip-if-running
                --stop-after-probe
                --probe "${CMAKE_SOURCE_DIR}/scripts/funq/probe_donut.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_tests_properties(funq_donut PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 90
        LABELS "funq")
else()
    message(STATUS "未找到 Python 解释器，跳过 funq UI 测试")
endif()
