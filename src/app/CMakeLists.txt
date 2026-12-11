add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.cpp
    mainwindow.h
    ui/windowframe/titlebar.cpp
    ui/windowframe/titlebar.h
    ui/windowframe/windowbutton.cpp
    ui/windowframe/windowbutton.h
    ui/windowframe/windowbutton_p.h
    resources/app.qrc)

target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(${PROJECT_NAME} PRIVATE common Qt5::Widgets QWindowKit::Widgets)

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
