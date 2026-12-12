add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow_base.cpp
    mainwindow_base.h
    ../core/config/config_defs.h
    ../core/config/config_manager.cpp
    ../core/config/config_manager.h
    games/tetris/tetris_model.cpp
    games/tetris/tetris_model.h
    pages/about_page.cpp
    pages/about_page.h
    pages/settings_page.cpp
    pages/settings_page.h
    pages/tetris_page.cpp
    pages/tetris_page.h
    style/style_sheet.cpp
    style/style_sheet.h
    ui/games/tetris_widget.cpp
    ui/games/tetris_widget.h
    ui/tabs/tab_scroll_frame.cpp
    ui/tabs/tab_scroll_frame.h
    ui/tabs/tabbar_style.cpp
    ui/tabs/tabbar_style.h
    ui/windowframe/titlebar.cpp
    ui/windowframe/titlebar.h
    ui/widgets/no_shadow_combobox.cpp
    ui/widgets/no_shadow_combobox.h
    ui/windowframe/windowbutton.cpp
    ui/windowframe/windowbutton.h
    ui/windowframe/windowbutton_p.h
    resources/app.qrc)

# src 是为了 "core/config/..." 与 "funq_embed/..." 这类顶层包含
target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::Widgets QWindowKit::Widgets)

# 应用版本号：关于页与 QCoreApplication::applicationVersion 用
target_compile_definitions(${PROJECT_NAME} PRIVATE APP_VERSION="${PROJECT_VERSION}")

# 内嵌 funq 服务端：始终编进程序，运行时 QWIDGET_FUNQ=1 打开（默认关闭）
target_link_libraries(${PROJECT_NAME} PRIVATE funq_embed)

# 样式表放 exe 旁的 qss/app/ 下，改样式不用重编（不进 qrc）
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/styles"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/qss"
    COMMENT "复制样式表到底座层与项目层 qss/")

if(WIN32)
    # .rc 里带应用图标、清单与版本信息；exe 的图标、版本页都从这里来
    set(APP_TARGET_NAME ${PROJECT_NAME})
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
    target_sources(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")

    # 清单已经在 app.rc 里以资源形式嵌入；链接器再生成一份会撞车
    # （CVTRES CVT1100 资源重复：MANIFEST 类型 1 语言 0x0409）
    if(MSVC)
        target_link_options(${PROJECT_NAME} PRIVATE "/MANIFEST:NO")
    endif()
endif()

# run_app.bat 里把 Qt 的 DLL 目录拼进 PATH，双击即可启动
if(WIN32)
    get_target_property(_qt_qmake Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(EXTRA_PATH_DIRS "${_qt_qmake}" DIRECTORY)
endif()

# 生成 bin/run_app.bat（双击/IDE 直接跑，不用配 PATH）
set(TARGET_NAME ${PROJECT_NAME})
configure_run_script(run_app)
