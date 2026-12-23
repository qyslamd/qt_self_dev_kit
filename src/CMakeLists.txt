# 项目级库（阶段 1 先用静态库验证目录和依赖边界）
add_subdirectory(tour)
add_subdirectory(qt_markdown_view)

set(FUNQ_SERVER_DIR "${CMAKE_SOURCE_DIR}/3rdparty/funq-master/server/libFunq")

set(QT_SELF_DEV_KIT_SOURCES
    core/config/config_defs.h
    core/config/config_manager.cpp
    core/config/config_manager.h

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
    theme/theme_style.cpp
    theme/theme_style.h

    widgets/arc_gauge.cpp
    widgets/arc_gauge.h
    widgets/attitude_indicator.cpp
    widgets/attitude_indicator.h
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

    shell/banner.cpp
    shell/banner.h
    shell/mainwindow_base.cpp
    shell/mainwindow_base.h
    shell/systembutton.cpp
    shell/systembutton.h
    shell/tab_scroll_frame.cpp
    shell/tab_scroll_frame.h
    shell/tabbar_style.cpp
    shell/tabbar_style.h
    shell/titlebar.cpp
    shell/titlebar.h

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
list(APPEND QT_SELF_DEV_KIT_SOURCES ${CORE_RESOURCES_CPP})

add_library(qt_self_dev_kit STATIC ${QT_SELF_DEV_KIT_SOURCES})
add_library(qt_self_dev_kit::core ALIAS qt_self_dev_kit)

set_target_properties(qt_self_dev_kit PROPERTIES
    AUTOMOC ON
)

target_include_directories(qt_self_dev_kit
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/qt_markdown_view"
    PRIVATE
        "${FUNQ_SERVER_DIR}"
)

target_link_libraries(qt_self_dev_kit
    PUBLIC
        Qt5::Widgets
        Qt5::Svg
        Qt5::PrintSupport
    PRIVATE
        Qt5::Network
        Qt5::Test
        QWindowKit::Widgets
        material_color_utilities
        tour
        qt_markdown_view
)

if(MSVC)
    target_compile_options(qt_self_dev_kit PRIVATE /W4 /WX- /EHsc)
endif()
