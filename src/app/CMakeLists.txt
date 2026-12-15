set(TARGET_NAME "qwidget_new_ui")

add_executable(${TARGET_NAME} WIN32
    main.cpp
    core/config/config_defs.h
    core/config/config_manager.cpp
    core/config/config_manager.h
    pages/about/about_banner.cpp
    pages/about/about_banner.h
    pages/about/about_page.cpp
    pages/about/about_page.h
    pages/gallery/style_gallery_page.cpp
    pages/gallery/style_gallery_page.h
    pages/about/big_text.cpp
    pages/about/big_text.h
    pages/donut/donut_menu.cpp
    pages/donut/donut_menu.h
    pages/donut/donut_page.cpp
    pages/donut/donut_page.h
    pages/guide/guide_page.cpp
    pages/guide/guide_page.h
    pages/guide/tour_bubble.cpp
    pages/guide/tour_bubble.h
    pages/guide/tour_bridge.cpp
    pages/guide/tour_bridge.h
    pages/guide/tour_geometry.cpp
    pages/guide/tour_geometry.h
    pages/guide/tour_overlay.cpp
    pages/guide/tour_overlay.h
    pages/home/home_page.cpp
    pages/home/home_page.h
    pages/settings/funq_demo_hud.cpp
    pages/settings/funq_demo_hud.h
    pages/settings/funq_demo_panel.cpp
    pages/settings/funq_demo_panel.h
    pages/settings/settings_page.cpp
    pages/settings/settings_page.h
    pages/tetris/tetris_board.cpp
    pages/tetris/tetris_board.h
    pages/tetris/tetris_model.cpp
    pages/tetris/tetris_model.h
    pages/tetris/tetris_page.cpp
    pages/tetris/tetris_page.h
    pages/toolbox/toolbox_page.cpp
    pages/toolbox/toolbox_page.h
    pages/toast/toast_page.cpp
    pages/toast/toast_page.h
    shared/click_ripple.cpp
    shared/click_ripple.h
    shared/funq_demo_runner.cpp
    shared/funq_demo_runner.h
    shared/hover_button.cpp
    shared/hover_button.h
    shared/no_shadow_combobox.cpp
    shared/no_shadow_combobox.h
    shared/quick_switch.cpp
    shared/quick_switch.h
    shared/tooltip_bubble.cpp
    shared/tooltip_bubble.h
    shared/theme_style.cpp
    shared/toast.cpp
    shared/toast.h
    shared/theme_style.h
    shared/theme_switch_button.cpp
    shared/theme_switch_button.h
    shell/mainwindow.cpp
    shell/mainwindow.h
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
    resources/app.qrc)

# src/app 内用 "pages/..."、"shared/..." 这类顶层包含；src 给 "funq_embed/..."
target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(${TARGET_NAME} PRIVATE Qt5::Widgets QWindowKit::Widgets)

# 应用版本号：关于页与 QCoreApplication::applicationVersion 用
target_compile_definitions(${TARGET_NAME} PRIVATE APP_VERSION="${PROJECT_VERSION}")

# 一键演示要用的解释器路径：构建期就定下来，运行期不用猜
include("${CMAKE_SOURCE_DIR}/cmake/funq_python.cmake")
resolve_funq_python(FUNQ_DEMO_PYTHON)
target_compile_definitions(${TARGET_NAME} PRIVATE FUNQ_DEMO_PYTHON="${FUNQ_DEMO_PYTHON}")

# 内嵌 funq 服务端：始终编进程序，运行时 QWIDGET_FUNQ=1 打开（默认关闭）
target_link_libraries(${TARGET_NAME} PRIVATE funq_embed)

# 样式表放 exe 旁的 qss/ 下（base/*.qss 与 app.qss），改样式不用重编（不进 qrc）
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/styles"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/qss"
    COMMENT "复制样式表到 qss/（base/ 与 app.qss）")

# 一键演示的探针随 exe 走：脚本、funq 客户端包、别名表都放到
# applicationDirPath()/funq/ 下，运行期不再依赖源码树
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/scripts/funq"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/funq"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/3rdparty/funq-master/client/funq"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/funq/funq"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/src/funq_target.alias"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/funq/funq_target.alias"
    COMMENT "复制 funq 探针、客户端与别名表到 exe 旁的 funq/")

if(WIN32)
    # .rc 里带应用图标、清单与版本信息；exe 的图标、版本页都从这里来
    set(APP_TARGET_NAME ${TARGET_NAME})
    set(APP_DISPLAY_NAME "QWidget New UI")
    set(APP_COMPANY_NAME "qwidget_new_ui")
    set(APP_COPYRIGHT "Copyright qwidget_new_ui")
    set(APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/app_icon.ico")
    set(APP_MANIFEST_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.manifest")

    # 版本页显示哪次构建：取短 hash，工作区有改动时加 -dirty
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
