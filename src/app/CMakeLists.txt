add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.cpp
    mainwindow.h
    ../core/config/config_defs.h
    ../core/config/config_manager.cpp
    ../core/config/config_manager.h
    pages/about_page.cpp
    pages/about_page.h
    pages/settings_page.cpp
    pages/settings_page.h
    style/style_sheet.cpp
    style/style_sheet.h
    ui/tabs/tabbar_style.cpp
    ui/tabs/tabbar_style.h
    ui/windowframe/titlebar.cpp
    ui/windowframe/titlebar.h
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

# 内嵌 funq 服务端：编进程序，运行时 QWIDGET_FUNQ=1 打开（默认关闭）
if(TARGET funq_embed)
    target_link_libraries(${PROJECT_NAME} PRIVATE funq_embed)
    target_compile_definitions(${PROJECT_NAME} PRIVATE APP_FUNQ_EMBED)
endif()

# 样式表放 exe 旁的 qss/app/ 下，改样式不用重编（不进 qrc）
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/styles"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/qss/app"
    COMMENT "复制样式表到 qss/app")

if(WIN32)
    # 版本信息；图标与 manifest 也在 app.rc.in 里加
    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/template/app.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/app.rc"
        @ONLY)
    target_sources(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
endif()

# run_app.bat 里把 Qt 的 DLL 目录拼进 PATH，双击即可启动
if(WIN32)
    get_target_property(_qt_qmake Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(EXTRA_PATH_DIRS "${_qt_qmake}" DIRECTORY)
endif()

# 生成 bin/run_app.bat（双击/IDE 直接跑，不用配 PATH）
set(TARGET_NAME ${PROJECT_NAME})
configure_run_script(run_app)
