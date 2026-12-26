include("${CMAKE_SOURCE_DIR}/cmake/test_helpers.cmake")

# C++ 单元测试源码；UI 自动化探针脚本放在 tests/ui，重复运行脚本在 tests/scripts。

set(APP_SOURCE_DIR "${CMAKE_SOURCE_DIR}/app/qsdk_gallery")
set(LIB_SOURCE_DIR "${CMAKE_SOURCE_DIR}/src")

# 引导几何：纯函数，只依赖 Qt Core 的矩形类型
add_unit_test(NAME tour_geometry_test
    SOURCES
        tour_geometry_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
        "${CMAKE_SOURCE_DIR}/src/tour"
    QT_MODULES Core)

# 俄罗斯方块模型测试：纯 C++，不依赖 Qt 控件
add_unit_test(NAME tetris_model_test
    SOURCES
        tetris_model_test.cpp
        "${APP_SOURCE_DIR}/pages/tetris/tetris_model.cpp"
    INCLUDES
        "${APP_SOURCE_DIR}"
        "${LIB_SOURCE_DIR}")

# 引导演示层：跨主题切换后气泡仍保持在遮罩上方
add_unit_test(NAME tour_overlay_zorder_test
    SOURCES
        tour_overlay_zorder_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
        "${CMAKE_SOURCE_DIR}/src/tour"
    QT_MODULES
        Widgets Test)

# 点击反馈：独立顶层浮层盖在宿主窗口和对话框上，点击穿透、随宿主隐藏
add_unit_test(NAME click_feedback_test
    TIMEOUT 60
    SOURCES
        click_feedback_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES
        Widgets Test)

# 控件拾取模式（PICK）：Shift+Ctrl 点控件时把路径与属性打到 Qt 日志
add_unit_test(NAME pick_mode_test
    NO_GTEST_MAIN
    SOURCES
        pick_mode_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES
        Widgets)

# 窗口尺寸跟踪：最大化/全屏时的 resize 不能覆盖普通尺寸
add_unit_test(NAME window_size_tracker_test
    SOURCES
        window_size_tracker_test.cpp
    INCLUDES
        "${APP_SOURCE_DIR}"
    QT_MODULES
        Core)

# 主题解析：配置值到 light/dark 的纯函数映射，只依赖 Qt Core 的 QString
add_unit_test(NAME theme_resolve_test
    SOURCES
        theme_resolve_test.cpp
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES Core)

# 应用级主题管理器：监听配置、合并刷新并广播 ThemeApplied
add_unit_test(NAME theme_manager_test
    NO_GTEST_MAIN
    TIMEOUT 30
    SOURCES
        theme_manager_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES Widgets)

# MD3 颜色角色：material-color-utilities 的 HCT/Fidelity scheme 生成结果
add_unit_test(NAME md3_palette_test
    SOURCES
        md3_palette_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES Gui)

# MD3 颜色选择对话框：Hex/RGB 输入联动与选中结果
add_unit_test(NAME md3_color_dialog_test
    NO_GTEST_MAIN
    SOURCES
        md3_color_dialog_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES
        Widgets Test
    ENV "QT_QPA_PLATFORM=offscreen")

# 标签条选中底色解析：纯颜色计算，系统深色标题栏不着色时也要和条底拉开对比
add_unit_test(NAME tab_palette_test
    SOURCES
        tab_palette_test.cpp
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES Gui)

# 图标染色公共入口：保留源图 alpha 与 DPR，QIcon 按逻辑尺寸乘 DPR 出图
add_unit_test(NAME icon_tint_test
    NO_GTEST_MAIN
    SOURCES
        icon_tint_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES
        Widgets
    ENV "QT_QPA_PLATFORM=offscreen")

# 文档中心：文档清单、导航历史、阅读样式与大纲控件
add_unit_test(NAME docs_catalog_test
    SOURCES
        docs_catalog_test.cpp
        "${APP_SOURCE_DIR}/pages/help_doc/docs_catalog.cpp"
    INCLUDES
        "${APP_SOURCE_DIR}"
        "${LIB_SOURCE_DIR}"
    QT_MODULES Core)

add_unit_test(NAME docs_navigation_history_test
    SOURCES
        docs_navigation_history_test.cpp
    INCLUDES
        "${APP_SOURCE_DIR}"
        "${LIB_SOURCE_DIR}"
    QT_MODULES Core)

add_unit_test(NAME docs_reader_style_test
    SOURCES
        docs_reader_style_test.cpp
        "${APP_SOURCE_DIR}/pages/help_doc/docs_reader_style.cpp"
    INCLUDES
        "${APP_SOURCE_DIR}"
        "${LIB_SOURCE_DIR}"
    QT_MODULES Gui Core)

add_unit_test(NAME markdown_outline_widget_test
    SOURCES
        markdown_outline_widget_test.cpp
        "${APP_SOURCE_DIR}/pages/help_doc/markdown_outline_widget.cpp"
    INCLUDES
        "${APP_SOURCE_DIR}"
        "${LIB_SOURCE_DIR}"
        "${CMAKE_SOURCE_DIR}/src/qt_markdown_view"
    QT_MODULES Widgets
    ENV "QT_QPA_PLATFORM=offscreen")

# Ribbon 窗口壳：功能区资源、主题样式展开与深浅切换刷新
add_unit_test(NAME ribbon_shell_test
    NO_GTEST_MAIN
    SOURCES
        ribbon_shell_test.cpp
    LIBS
        qt_self_dev_kit
    INCLUDES
        "${LIB_SOURCE_DIR}"
    QT_MODULES
        Widgets
    ENV "QT_QPA_PLATFORM=offscreen"
    TIMEOUT 30)

# 日志核心：不链 Qt、不需要 Qt 在 PATH 上
add_unit_test(NAME log_core_test
    SOURCES log_core_test.cpp
    LIBS qt_self_dev_kit_log_core
    LABELS LOG
    TIMEOUT 30)

# 日志 Qt 桥：Qt 消息 handler、配置热更新与 LogStore
add_unit_test(NAME log_bridge_test
    SOURCES log_bridge_test.cpp
    LIBS qt_self_dev_kit
    INCLUDES "${LIB_SOURCE_DIR}"
    QT_MODULES Core
    LABELS LOG
    TIMEOUT 30)

# UI 自动化测试：拉起本应用并用内嵌 funq 驱动界面，全程不碰真实鼠标。
# 已有实例在跑时 launcher 以 77 退出，ctest 记为 SKIP。
include("${CMAKE_SOURCE_DIR}/cmake/funq_tests.cmake")
funq_tests_resolve_python(FUNQ_PYTHON)
if(FUNQ_PYTHON)
    message(STATUS "UI 探针测试使用 Python: ${FUNQ_PYTHON}")
endif()

set(_funq_launcher "${CMAKE_SOURCE_DIR}/tests/ui/funq_app.py")

funq_tests_add_probe(NAME funq_smoke PORT 9021 TIMEOUT 180
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_smoke.py")
funq_tests_add_probe(NAME funq_click_pacing PORT 9031 TIMEOUT 30 KEEP_CLICK_FEEDBACK
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_click_pacing.py")
funq_tests_add_probe(NAME funq_fullscreen PORT 9029 TIMEOUT 60
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_fullscreen.py")
funq_tests_add_probe(NAME funq_banner PORT 9027 TIMEOUT 60
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_banner.py")
funq_tests_add_probe(NAME funq_pages PORT 9028 TIMEOUT 120
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_pages.py")
# 俄罗斯方块自动对局耗时较长，标 slow 只在 nightly/手动工作流或 ctest -L slow 时跑
funq_tests_add_probe(NAME funq_tetris PORT 9038 TIMEOUT 240 SLOW
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_tetris.py")
funq_tests_add_probe(NAME funq_guide PORT 9023 TIMEOUT 120
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_guide.py")
funq_tests_add_probe(NAME funq_guide_bridge PORT 9026 TIMEOUT 60
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_guide_bridge.py")
funq_tests_add_probe(NAME funq_toolbox PORT 9024 TIMEOUT 60
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_toolbox.py")
funq_tests_add_probe(NAME funq_toast PORT 9025 TIMEOUT 60
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_toast.py")
# 环形菜单稳定后改动很少，耗时又长，标 slow 按需运行
funq_tests_add_probe(NAME funq_donut PORT 9022 TIMEOUT 150 SLOW
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_donut.py")
funq_tests_add_probe(NAME funq_ring PORT 9041 TIMEOUT 90
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_ring.py")
funq_tests_add_probe(NAME funq_tilegrid PORT 9042 TIMEOUT 90
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_tilegrid.py")
# 能力探针：grab 成位图后按像素断言（自绘、悬停弹出、扇出子环、进度环），耗时较长标 slow
funq_tests_add_probe(NAME funq_donut_capability PORT 9030 TIMEOUT 180 SLOW
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_donut_capability.py")
funq_tests_add_probe(NAME funq_settings PORT 9032 TIMEOUT 150
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_settings.py")
funq_tests_add_probe(NAME funq_logs PORT 9046 TIMEOUT 120
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_logs.py")
funq_tests_add_probe(NAME funq_controls PORT 9043 TIMEOUT 240
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_controls.py")
funq_tests_add_probe(NAME funq_gauges PORT 9045 TIMEOUT 120
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_gauges.py")
funq_tests_add_probe(NAME funq_docs PORT 9044 TIMEOUT 120
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_docs.py")
funq_tests_add_probe(NAME funq_stylesheet PORT 9047 TIMEOUT 90
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_stylesheet.py")
# 视觉回归：grab MD3 控件预览页并与 tests/ui/golden/visual 基准比较；
# 基准更新：FUNQ_UPDATE_GOLDEN=1 运行 tests/ui/funq_app.py --probe tests/ui/probe_visual.py
funq_tests_add_probe(NAME funq_visual PORT 9048 TIMEOUT 120
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_visual.py"
    ENV "QT_SCALE_FACTOR=1")
# 别名表健康检查：打开全部页面后逐个解析 funq_target.alias
funq_tests_add_probe(NAME funq_alias PORT 9049 TIMEOUT 90
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_alias_health.py")
# MD3 控件真实点击/拖拽/键盘交互
funq_tests_add_probe(NAME funq_md3 PORT 9050 TIMEOUT 90
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_md3_interaction.py")
funq_tests_add_probe(NAME funq_tooltip PORT 9034 TIMEOUT 60
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_tooltip.py")
funq_tests_add_probe(NAME funq_shell PORT 9036 TIMEOUT 90
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_shell.py")
funq_tests_add_probe(NAME funq_home PORT 9037 TIMEOUT 90
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_home.py")
funq_tests_add_probe(NAME funq_demo PORT 9033 TIMEOUT 240
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_funq_demo.py")
funq_tests_add_probe(NAME funq_close PORT 9039 TIMEOUT 40
    LAUNCHER "${_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_close.py")

# SARibbon 窗口壳示例：拉起 ribbon_gallery，用 funq 驱动页面/主题/横幅/设置页
set(_ribbon_funq_launcher "${CMAKE_SOURCE_DIR}/tests/ui/ribbon_funq_app.py")
funq_tests_add_probe(NAME funq_ribbon PORT 9051 TIMEOUT 90
    LAUNCHER "${_ribbon_funq_launcher}" PROBE "${CMAKE_SOURCE_DIR}/tests/ui/probe_ribbon.py")
