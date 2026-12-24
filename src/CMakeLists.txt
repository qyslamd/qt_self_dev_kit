set(FUNQ_SERVER_DIR "${CMAKE_SOURCE_DIR}/3rdparty/funq-master/server/libFunq")
find_package(Threads REQUIRED)

set(QT_SELF_DEV_KIT_SOURCES
    config/config_defs.h
    config/config_manager.cpp
    config/config_manager.h

    logging/log_store.cpp
    logging/log_store.h
    logging/qt_log_sink.cpp
    logging/qt_log_sink.h
    logging/logger.cpp
    logging/logger.h
    logging/log_panel.cpp
    logging/log_panel.h

    theme/cursor_theme_manager.cpp
    theme/cursor_theme_manager.h
    theme/design_tokens.h
    theme/md3_palette.cpp
    theme/md3_palette.h
    theme/svg_icon.cpp
    theme/svg_icon.h
    theme/system_theme.cpp
    theme/system_theme.h
    theme/tab_palette.h
    theme/theme_paint.h
    theme/theme_resolve.h
    theme/theme_manager.cpp
    theme/theme_manager.h
    theme/theme_style.cpp
    theme/theme_style.h

    widgets/arc_gauge.cpp
    widgets/arc_gauge.h
    widgets/attitude_indicator.cpp
    widgets/attitude_indicator.h
    widgets/banner.cpp
    widgets/banner.h
    widgets/calendar_picker.cpp
    widgets/calendar_picker.h
    widgets/chart_widget.cpp
    widgets/chart_widget.h
    widgets/circle_progress.cpp
    widgets/circle_progress.h
    widgets/click_feedback.cpp
    widgets/click_feedback.h
    widgets/date_picker.cpp
    widgets/date_picker.h
    widgets/dot_circle_progress.cpp
    widgets/dot_circle_progress.h
    widgets/gauge_base.cpp
    widgets/gauge_base.h
    widgets/half_gauge.cpp
    widgets/half_gauge.h
    widgets/hourglass_progress.cpp
    widgets/hourglass_progress.h
    widgets/hover_button.cpp
    widgets/hover_button.h
    widgets/md3_button.cpp
    widgets/md3_button.h
    widgets/md3_color_dialog.cpp
    widgets/md3_color_dialog.h
    widgets/needle_gauge.cpp
    widgets/needle_gauge.h
    widgets/no_shadow_combobox.cpp
    widgets/no_shadow_combobox.h
    widgets/picker_column.cpp
    widgets/picker_column.h
    widgets/picker_panel.cpp
    widgets/picker_panel.h
    widgets/progress_bar.cpp
    widgets/progress_bar.h
    widgets/progress_base.cpp
    widgets/progress_base.h
    widgets/quick_switch.cpp
    widgets/quick_switch.h
    widgets/realtime_plot_widget.cpp
    widgets/realtime_plot_widget.h
    widgets/ring_gauge.cpp
    widgets/ring_gauge.h
    widgets/segmented_switch.cpp
    widgets/segmented_switch.h
    widgets/smooth_scroll_delegate.cpp
    widgets/smooth_scroll_delegate.h
    widgets/time_picker.cpp
    widgets/time_picker.h
    widgets/toast.cpp
    widgets/toast.h
    widgets/tooltip_bubble.cpp
    widgets/tooltip_bubble.h
    widgets/water_progress.cpp
    widgets/water_progress.h
    widgets/win10_progress.cpp
    widgets/win10_progress.h

    shell/mainwindow_base.cpp
    shell/mainwindow_base.h
    shell/ribbon_mainwindow_base.cpp
    shell/ribbon_mainwindow_base.h
    shell/systembutton.cpp
    shell/systembutton.h
    shell/tab_scroll_frame.cpp
    shell/tab_scroll_frame.h
    shell/tabbar_style.cpp
    shell/tabbar_style.h
    shell/titlebar.cpp
    shell/titlebar.h

    tour/tour_bridge.cpp
    tour/tour_bridge.h
    tour/tour_bubble_placer.cpp
    tour/tour_bubble_placer.h
    tour/tour_bubble_view.cpp
    tour/tour_bubble_view.h
    tour/tour_catalog.cpp
    tour/tour_catalog.h
    tour/tour_colors.cpp
    tour/tour_colors.h
    tour/tour_controller.cpp
    tour/tour_controller.h
    tour/tour_countdown.cpp
    tour/tour_countdown.h
    tour/tour_highlight_presenter.h
    tour/tour_highlight_request.cpp
    tour/tour_highlight_request.h
    tour/tour_highlight_service.cpp
    tour/tour_highlight_service.h
    tour/tour_homepage.cpp
    tour/tour_homepage.h
    tour/tour_mask_geometry.cpp
    tour/tour_mask_geometry.h
    tour/tour_menu.cpp
    tour/tour_menu.h
    tour/tour_overlay.cpp
    tour/tour_overlay.h
    tour/tour_overlay_mask.cpp
    tour/tour_overlay_mask.h
    tour/tour_overlay_presenter.cpp
    tour/tour_overlay_presenter.h
    tour/tour_style.cpp
    tour/tour_style.h
    tour/tour_target_resolver.h
    tour/tour_widget_resolver.cpp
    tour/tour_widget_resolver.h

    qt_markdown_view/html_escape.cpp
    qt_markdown_view/html_escape.h
    qt_markdown_view/markdown_render_context.cpp
    qt_markdown_view/markdown_render_context.h
    qt_markdown_view/markdown_render_context_internal.h
    qt_markdown_view/markdown_theme.cpp
    qt_markdown_view/markdown_theme.h
    qt_markdown_view/markdown_types.h
    qt_markdown_view/qt_markdown_view.cpp
    qt_markdown_view/qt_markdown_view.h
    qt_markdown_view/mdhtml_c_client.cpp
    qt_markdown_view/mdhtml_c_client.h
    qt_markdown_view/mermaid_svg_cleanup.cpp
    qt_markdown_view/mermaid_svg_cleanup.h
    qt_markdown_view/qt_md_font_metrics.cpp
    qt_markdown_view/qt_md_font_metrics.h
    qt_markdown_view/render_cache.cpp
    qt_markdown_view/render_cache.h
    qt_markdown_view/render_diagnostics.cpp
    qt_markdown_view/render_diagnostics.h
    qt_markdown_view/render_keys.cpp
    qt_markdown_view/render_keys.h
    qt_markdown_view/svg_rasterizer.cpp
    qt_markdown_view/svg_rasterizer.h

    funq_embed/funq_embed.cpp
    funq_embed/funq_embed.h

    ${FUNQ_SERVER_DIR}/delayedresponse.cpp
    ${FUNQ_SERVER_DIR}/delayedresponse.h
    ${FUNQ_SERVER_DIR}/dragndropresponse.cpp
    ${FUNQ_SERVER_DIR}/dragndropresponse.h
    ${FUNQ_SERVER_DIR}/funq.cpp
    ${FUNQ_SERVER_DIR}/funq.h
    ${FUNQ_SERVER_DIR}/json.cpp
    ${FUNQ_SERVER_DIR}/json.h
    ${FUNQ_SERVER_DIR}/jsonclient.cpp
    ${FUNQ_SERVER_DIR}/jsonclient.h
    ${FUNQ_SERVER_DIR}/objectpath.cpp
    ${FUNQ_SERVER_DIR}/objectpath.h
    ${FUNQ_SERVER_DIR}/pick.cpp
    ${FUNQ_SERVER_DIR}/pick.h
    ${FUNQ_SERVER_DIR}/player.cpp
    ${FUNQ_SERVER_DIR}/protocole.cpp
    ${FUNQ_SERVER_DIR}/protocole.h
    ${FUNQ_SERVER_DIR}/shortcutresponse.cpp
    ${FUNQ_SERVER_DIR}/shortcutresponse.h
)

set(CORE_RESOURCES resources/core.qrc)
qt5_add_resources(CORE_RESOURCES_CPP ${CORE_RESOURCES})
set(TOUR_RESOURCES tour/tour_res.qrc)
qt5_add_resources(TOUR_RESOURCES_CPP ${TOUR_RESOURCES})
list(APPEND QT_SELF_DEV_KIT_SOURCES ${CORE_RESOURCES_CPP} ${TOUR_RESOURCES_CPP})

# SARibbon 中文翻译：.ts 在源码树里，.qm 编到构建目录再嵌进资源。
# 没有 LinguistTools 时跳过，资源不存在时 RibbonMainWindowBase 不装翻译器
# 不带 CONFIG 的 find_package(Qt5LinguistTools) 认不到 local.cmake 的 Qt5_DIR；
# 走 Qt5 组件的 LinguistTools 才跟其它 Qt 模块同一套查找路径
find_package(Qt5 COMPONENTS LinguistTools CONFIG QUIET)
if(Qt5LinguistTools_FOUND)
    qt5_add_translation(RIBBON_QM_FILES resources/translations/SARibbon_zh_CN.ts)
    set(SARIBBON_QM_FILE "${CMAKE_CURRENT_BINARY_DIR}/SARibbon_zh_CN.qm")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/translations/i18n.qrc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/ribbon_i18n.qrc"
        @ONLY)
    qt5_add_resources(RIBBON_I18N_CPP "${CMAKE_CURRENT_BINARY_DIR}/ribbon_i18n.qrc")
    list(APPEND QT_SELF_DEV_KIT_SOURCES ${RIBBON_QM_FILES} ${RIBBON_I18N_CPP})
endif()

# 日志核心：不依赖 Qt，只链 spdlog 与标准库。
# 单独成静态库是为了让 Qt-free 单测能脱离 Qt 运行；它会被私有链进共享库，
# spdlog 不进入 qt_self_dev_kit 的公开依赖。
add_library(qt_self_dev_kit_log_core STATIC
    logging/log_level.h
    logging/log_types.h
    logging/log_pattern.cpp
    logging/log_pattern.h
    logging/log_redactor.cpp
    logging/log_redactor.h
    logging/log_core.cpp
    logging/log_core.h
)
target_include_directories(qt_self_dev_kit_log_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_link_libraries(qt_self_dev_kit_log_core PUBLIC
    spdlog::spdlog
    Threads::Threads
)

add_library(qt_self_dev_kit SHARED ${QT_SELF_DEV_KIT_SOURCES})
add_library(qt_self_dev_kit::core ALIAS qt_self_dev_kit)

set_target_properties(qt_self_dev_kit PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
)

target_compile_definitions(qt_self_dev_kit PRIVATE QT_SELF_DEV_KIT_LIBRARY)

target_include_directories(qt_self_dev_kit
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/qt_markdown_view"
        # SARibbon 公共头：应用可直接 include 并调用分类/面板/动作 API
        "${CMAKE_SOURCE_DIR}/3rdparty/SARibbon-2.5.7/src/SARibbonBar"
        "${CMAKE_SOURCE_DIR}/3rdparty/SARibbon-2.5.7/src/SARibbonBar/colorWidgets"
    PRIVATE
        "${FUNQ_SERVER_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tour"
)

# SARibbon 的 frameless / snap 宏随 Qt 版本变化（Qt < 5.14 关闭 frameless），
# 以其实际 PUBLIC 定义为准透传给消费方，避免这里写死与 SARibbon 编译配置不一致
# 消费方按导入使用 SARibbon 符号；本库自身编译时与静态 SARibbon 一致按导出编译
get_target_property(_saribbon_public_defs SARibbonBar INTERFACE_COMPILE_DEFINITIONS)
if(NOT _saribbon_public_defs)
    set(_saribbon_public_defs)
endif()
target_compile_definitions(qt_self_dev_kit
    PUBLIC ${_saribbon_public_defs}
    PRIVATE SA_RIBBON_BAR_MAKE_LIB SA_COLOR_WIDGETS_MAKE_LIB
)

set(_qt_self_dev_kit_private_libs
    qt_self_dev_kit_log_core
    Qt5::Network
    Qt5::Test
    QWindowKit::Widgets
    SARibbonBar
    material_color_utilities
    qlitehtml
    qlitemd::mdhtml_c
    Threads::Threads
)

option(QLITEMD_QT_ENABLE_RESVG "Use resvg when the core SDK provides it" ON)
if(QLITEMD_QT_ENABLE_RESVG AND TARGET qlitemd::resvg)
    target_compile_definitions(qt_self_dev_kit PRIVATE QLITEMD_QT_HAS_RESVG=1)
    list(APPEND _qt_self_dev_kit_private_libs qlitemd::resvg)
endif()

target_link_libraries(qt_self_dev_kit
    PUBLIC
        Qt5::Widgets
        Qt5::Svg
        Qt5::PrintSupport
    PRIVATE
        ${_qt_self_dev_kit_private_libs}
)

if(MSVC)
    target_compile_options(qt_self_dev_kit PRIVATE /W4 /WX- /EHsc)
    # 静态 SARibbon 整库进入 DLL：所有带 dllexport 的目标文件都被链接并导出，
    # 应用使用示例中未调到过的 SARibbon 公共 API 时也不会缺符号
    target_link_options(qt_self_dev_kit PRIVATE
        "/WHOLEARCHIVE:$<TARGET_FILE:SARibbonBar>")
endif()
