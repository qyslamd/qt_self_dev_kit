set(TARGET_NAME "qsdk_gallery")

add_executable(${TARGET_NAME}
    "${CMAKE_SOURCE_DIR}/app/common/theme/cursor_theme_manager.cpp"
    "${CMAKE_SOURCE_DIR}/app/common/theme/cursor_theme_manager.h"
    "${CMAKE_SOURCE_DIR}/app/common/resources/cursors.qrc"
    main.cpp
    mainwindow.cpp
    mainwindow.h
    config/app_config_cmdline.cpp
    config/app_config_cmdline.h
    config/app_config_defs.h
    util/window_size_tracker.h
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
    pages/common/catalog_button.h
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
    pages/guide/tour_homepage.cpp
    pages/guide/tour_homepage.h
    pages/guide/tour_menu.cpp
    pages/guide/tour_menu.h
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
    pages/stylesheet/button_style_page.cpp
    pages/stylesheet/button_style_page.h
    pages/stylesheet/check_style_page.cpp
    pages/stylesheet/check_style_page.h
    pages/stylesheet/container_style_page.cpp
    pages/stylesheet/container_style_page.h
    pages/stylesheet/input_style_page.cpp
    pages/stylesheet/input_style_page.h
    pages/stylesheet/item_view_editor_delegate.h
    pages/stylesheet/label_style_page.cpp
    pages/stylesheet/label_style_page.h
    pages/stylesheet/list_style_page.cpp
    pages/stylesheet/list_style_page.h
    pages/stylesheet/menu_style_page.cpp
    pages/stylesheet/menu_style_page.h
    pages/stylesheet/progress_style_page.cpp
    pages/stylesheet/progress_style_page.h
    pages/stylesheet/scrollbar_style_page.cpp
    pages/stylesheet/scrollbar_style_page.h
    pages/stylesheet/stylesheet_gallery_page.cpp
    pages/stylesheet/stylesheet_gallery_page.h
    pages/stylesheet/stylesheet_section.h
    pages/stylesheet/tab_style_page.cpp
    pages/stylesheet/tab_style_page.h
    pages/stylesheet/table_style_page.cpp
    pages/stylesheet/table_style_page.h
    pages/stylesheet/tree_style_page.cpp
    pages/stylesheet/tree_style_page.h
    pages/stylesheet/widget_style_page.cpp
    pages/stylesheet/widget_style_page.h
    pages/tetris/tetris_board.cpp
    pages/tetris/tetris_board.h
    pages/tetris/tetris_model.cpp
    pages/tetris/tetris_model.h
    pages/tetris/tetris_page.cpp
    pages/tetris/tetris_page.h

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

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/app/common")

target_link_libraries(${TARGET_NAME} PRIVATE qt_self_dev_kit)

if(MSVC)
    target_link_options(${TARGET_NAME} PRIVATE "/STACK:33554432")
endif()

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

# 样式表放 exe 旁的 qss/ 下（库提供 base/*.qss，应用提供 app.qss）
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/src/resources/styles/base"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/qss/base"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/styles/app.qss"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/qss/app.qss"
    COMMENT "复制样式表到 qss/（库基础样式与 app.qss）")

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
    set(APP_DISPLAY_NAME "qsdk_gallery")
    set(APP_COMPANY_NAME "qt_self_dev_kit")
    set(APP_COPYRIGHT "Copyright qt_self_dev_kit")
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
