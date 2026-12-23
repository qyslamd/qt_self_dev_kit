set(TARGET_NAME "qwidget_new_ui")

add_executable(${TARGET_NAME}
    main.cpp
    core/config/config_defs.h
    core/config/config_manager.cpp
    core/config/config_manager.h
    funq_demo/demo_hud.cpp
    funq_demo/demo_hud.h
    funq_demo/demo_runner.cpp
    funq_demo/demo_runner.h
    funq_demo/demo_spec.h
    pages/about/about_banner.cpp
    pages/about/about_banner.h
    pages/about/about_page.cpp
    pages/about/about_page.h
    pages/about/big_text.cpp
    pages/about/big_text.h
    pages/controls/controls_page.cpp
    pages/controls/controls_page.h
    pages/grid/tile_card.cpp
    pages/grid/tile_card.h
    pages/grid/tile_grid_layout.cpp
    pages/grid/tile_grid_layout.h
    pages/grid/tile_grid_page.cpp
    pages/grid/tile_grid_page.h
    pages/grid/tile_grid_widget.cpp
    pages/grid/tile_grid_widget.h
    pages/gauges/gauges_page.cpp
    pages/gauges/gauges_page.h
    pages/ring/bagua_wheel.cpp
    pages/ring/bagua_wheel.h
    pages/ring/donut_menu.cpp
    pages/ring/donut_menu.h
    pages/ring/multi_ring_menu.cpp
    pages/ring/multi_ring_menu.h
    pages/ring/radial_navigator.cpp
    pages/ring/radial_navigator.h
    pages/ring/radial_navigator_v1.cpp
    pages/ring/radial_navigator_v1.h
    pages/ring/ring_page.cpp
    pages/ring/ring_page.h
    pages/guide/tour_topics.cpp
    pages/guide/tour_topics.h
    pages/home/home_page.cpp
    pages/home/home_page.h
    pages/settings/accent_color_grid.cpp
    pages/settings/accent_color_grid.h
    pages/settings/funq_demo_panel.cpp
    pages/settings/funq_demo_panel.h
    pages/settings/settings_page.cpp
    pages/settings/settings_page.h
    pages/settings/tab_appearance_picker.cpp
    pages/settings/tab_appearance_picker.h
    pages/tetris/tetris_board.cpp
    pages/tetris/tetris_board.h
    pages/tetris/tetris_model.cpp
    pages/tetris/tetris_model.h
    pages/tetris/tetris_page.cpp
    pages/tetris/tetris_page.h
    pages/toolbox/toolbox_page.cpp
    pages/toolbox/toolbox_page.h
    shared/arc_gauge.cpp
    shared/arc_gauge.h
    shared/attitude_indicator.cpp
    shared/attitude_indicator.h
    shared/circle_progress.cpp
    shared/circle_progress.h
    shared/dot_circle_progress.cpp
    shared/dot_circle_progress.h
    shared/gauge_base.cpp
    shared/gauge_base.h
    shared/half_gauge.cpp
    shared/half_gauge.h
    shared/hourglass_progress.cpp
    shared/hourglass_progress.h
    shared/needle_gauge.cpp
    shared/needle_gauge.h
    shared/progress_base.cpp
    shared/progress_base.h
    shared/ring_gauge.cpp
    shared/ring_gauge.h
    shared/theme_paint.h
    shared/water_progress.cpp
    shared/water_progress.h
    shared/win10_progress.cpp
    shared/win10_progress.h
    shared/click_feedback.cpp
    shared/click_feedback.h
    shared/calendar_picker.cpp
    shared/calendar_picker.h
    shared/chart_widget.cpp
    shared/chart_widget.h
    shared/date_picker.cpp
    shared/date_picker.h
    shared/picker_column.cpp
    shared/picker_column.h
    shared/picker_panel.cpp
    shared/picker_panel.h
    shared/progress_bar.cpp
    shared/progress_bar.h
    shared/realtime_plot_widget.cpp
    shared/realtime_plot_widget.h
    shared/smooth_scroll_delegate.cpp
    shared/smooth_scroll_delegate.h
    shared/svg_icon.cpp
    shared/svg_icon.h
    shared/time_picker.cpp
    shared/time_picker.h
    shared/cursor_theme_manager.cpp
    shared/cursor_theme_manager.h
    shared/hover_button.cpp
    shared/hover_button.h
    shared/md3_button.cpp
    shared/md3_button.h
    shared/md3_color_dialog.cpp
    shared/md3_color_dialog.h
    shared/no_shadow_combobox.cpp
    shared/no_shadow_combobox.h
    shared/quick_switch.cpp
    shared/quick_switch.h
    shared/segmented_switch.cpp
    shared/segmented_switch.h
    shared/tooltip_bubble.cpp
    shared/tooltip_bubble.h
    shared/md3_palette.cpp
    shared/md3_palette.h
    shared/theme_style.cpp
    shared/toast.cpp
    shared/toast.h
    shared/theme_style.h
    shared/system_theme.cpp
    shared/system_theme.h
    shared/tab_palette.h
    shared/tour_theme_bridge.cpp
    shared/tour_theme_bridge.h
    shared/window_size_tracker.h
    mainwindow.cpp
    mainwindow.h
    shell/banner.cpp
    shell/mainwindow_base.cpp
    shell/mainwindow_base.h
    shell/tab_scroll_frame.cpp
    shell/tab_scroll_frame.h
    shell/tabbar_style.cpp
    shell/tabbar_style.h
    shell/titlebar.cpp
    shell/titlebar.h
    shell/systembutton.cpp
    shell/systembutton.h
    pages/help_doc/docs_catalog.cpp
    pages/help_doc/docs_catalog.h
    pages/help_doc/docs_navigation_history.h
    pages/help_doc/docs_reader_style.cpp
    pages/help_doc/docs_reader_style.h
    pages/help_doc/docs_sidebar.cpp
    pages/help_doc/docs_sidebar.h
    pages/help_doc/docs_viewer_page.cpp
    pages/help_doc/docs_viewer_page.h
    pages/help_doc/image_lightbox.cpp
    pages/help_doc/image_lightbox.h
    pages/help_doc/markdown_outline_widget.cpp
    pages/help_doc/markdown_outline_widget.h
    resources/app.qrc)

# src/app 内用 "pages/..."、"shared/..." 这类顶层包含；src 给 "funq_embed/..."
target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(${TARGET_NAME}
  PRIVATE Qt5::Widgets Qt5::Svg Qt5::PrintSupport QWindowKit::Widgets tour qt_markdown_view
          material_color_utilities)

if(COMMAND qlitemd_copy_runtime)
    qlitemd_copy_runtime(${TARGET_NAME} RESVG)
endif()
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:qlitemd::mdhtml_c>"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    COMMENT "复制 qlitemd core SDK DLL 到输出目录")

# 关于页与 exe 版本资源共用的构建信息：短 hash，工作区有改动时加 -dirty
set(APP_GIT_HASH "")
find_package(Git QUIET)
if(Git_FOUND)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        OUTPUT_VARIABLE _git_hash
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
        RESULT_VARIABLE _git_rc)
    if(_git_rc EQUAL 0)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" status --porcelain
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            OUTPUT_VARIABLE _git_status
            ERROR_QUIET)
        if(_git_status)
            set(APP_GIT_HASH "${_git_hash}-dirty")
        else()
            set(APP_GIT_HASH "${_git_hash}")
        endif()
    endif()
endif()

# 应用版本号与 Git 提交：关于页与 QCoreApplication::applicationVersion 用
target_compile_definitions(${TARGET_NAME}
  PRIVATE APP_VERSION="${PROJECT_VERSION}"
          APP_GIT_HASH="${APP_GIT_HASH}")

# 一键演示要用的解释器路径：构建期就定下来，运行期不用猜
include("${CMAKE_SOURCE_DIR}/cmake/funq_tests.cmake")
funq_tests_resolve_python(APP_FUNQ_PYTHON)
target_compile_definitions(${TARGET_NAME}
  PRIVATE APP_FUNQ_PYTHON="${APP_FUNQ_PYTHON}")

# 内嵌 funq 服务端：始终编进程序，运行时 QWIDGET_FUNQ=1 打开（默认关闭）
target_link_libraries(${TARGET_NAME} PRIVATE funq_embed)

# 样式表放 exe 旁的 qss/ 下（base/*.qss 与 app.qss），改样式不用重编（不进 qrc）
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/styles"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/qss"
    COMMENT "复制样式表到 qss/（base/ 与 app.qss）")

# 界面字体放 exe 旁的 fonts/：不编进 qrc，启动时按路径注册，缺失时回退雅黑
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/fonts"
    COMMENT "复制界面字体到 fonts/（MiSans 与许可文件）")

# 应用内文档：构建目录直接运行和安装后运行都读取 exe 旁的 docs/
set(DOCS_SOURCE_DIR "${CMAKE_SOURCE_DIR}/docs")
set(DOCS_MANIFEST "${CMAKE_SOURCE_DIR}/docs/user/manifest.json")
if(EXISTS "${DOCS_MANIFEST}")
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E remove_directory
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/docs"
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/docs"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${DOCS_SOURCE_DIR}/guide"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/docs/guide"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${DOCS_MANIFEST}"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/docs/manifest.json"
        COMMENT "复制应用内文档到输出目录")
endif()

# 一键演示用的脚本随 exe 走：tests/ui（含 funq_kit 与别名表）和客户端包放到 exe 旁的 funq/
funq_tests_copy_runtime(TARGET ${TARGET_NAME}
    PROBE_SCRIPTS_DIR "${CMAKE_SOURCE_DIR}/tests/ui")

if(WIN32)
    # .rc 里带应用图标、清单与版本信息；exe 的图标、版本页都从这里来
    set(APP_TARGET_NAME ${TARGET_NAME})
    set(APP_DISPLAY_NAME "QWidget New UI")
    set(APP_COMPANY_NAME "qwidget_new_ui")
    set(APP_COPYRIGHT "Copyright qwidget_new_ui")
    set(APP_ICON_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/app_icon.ico")
    set(APP_MANIFEST_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.manifest")

    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/template/app.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/app.rc"
        @ONLY)
    target_sources(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")

    # 清单已经在 app.rc 里以资源形式嵌入；链接器再生成一份会撞车
    # （CVTRES CVT1100 资源重复：MANIFEST 类型 1 语言 0x0409）
    if(MSVC)
        target_link_options(${TARGET_NAME} PRIVATE "/MANIFEST:NO")
    endif()
endif()

# run_${TARGET_NAME}.bat 里把 Qt 的 DLL 目录拼进 PATH，双击即可启动
if(WIN32)
    get_target_property(_qt_qmake Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(EXTRA_PATH_DIRS "${_qt_qmake}" DIRECTORY)
endif()

# 生成 bin/run_${TARGET_NAME}.bat（双击/IDE 直接跑，不用配 PATH）
configure_run_script(run_${TARGET_NAME})
