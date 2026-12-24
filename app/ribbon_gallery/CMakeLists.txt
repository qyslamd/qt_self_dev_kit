set(TARGET_NAME "ribbon_gallery")

add_executable(${TARGET_NAME}
    "${CMAKE_SOURCE_DIR}/app/common/theme/cursor_theme_manager.cpp"
    "${CMAKE_SOURCE_DIR}/app/common/theme/cursor_theme_manager.h"
    "${CMAKE_SOURCE_DIR}/app/common/resources/cursors.qrc"
    main.cpp
    mainwindow.cpp
    mainwindow.h
    pages/settings/accent_color_grid.cpp
    pages/settings/accent_color_grid.h
    pages/settings/settings_page.cpp
    pages/settings/settings_page.h)

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/app/common")

# 只链接 qt_self_dev_kit：SARibbon 公共头与导入库由库的公开接口传递
target_link_libraries(${TARGET_NAME} PRIVATE qt_self_dev_kit)

# 应用版本号：QCoreApplication::applicationVersion 与启动日志用
target_compile_definitions(${TARGET_NAME} PRIVATE APP_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_link_options(${TARGET_NAME} PRIVATE "/STACK:33554432")
endif()

# 样式表放 exe 旁的 qss/ 下（库提供 base/*.qss，应用提供 app.qss）；
# 功能区专属 ribbon.qss 已在库资源里，不需要应用重复带
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/src/resources/styles/base"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/qss/base"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/styles/app.qss"
        "$<TARGET_FILE_DIR:${TARGET_NAME}>/qss/app.qss"
    COMMENT "复制样式表到 qss/（库基础样式与 ribbon_gallery 的 app.qss）")

if(WIN32)
    set(APP_TARGET_NAME ${TARGET_NAME})
    set(APP_DISPLAY_NAME "ribbon_gallery")
    set(APP_COMPANY_NAME "qt_self_dev_kit")
    set(APP_COPYRIGHT "Copyright qt_self_dev_kit")
    set(APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/app_icon.ico")
    set(APP_MANIFEST_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.manifest")

    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/template/app.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/app.rc"
        @ONLY)
    target_sources(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")

    if(MSVC)
        target_link_options(${TARGET_NAME} PRIVATE "/MANIFEST:NO")
    endif()
endif()

if(WIN32)
    get_target_property(_qt_qmake Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(EXTRA_PATH_DIRS "${_qt_qmake}" DIRECTORY)
endif()

configure_run_script(run_${TARGET_NAME})

# funq 探针运行环境（脚本、funq_kit 与客户端）随 exe 拷到 funq/
include("${CMAKE_SOURCE_DIR}/cmake/funq_tests.cmake")
funq_tests_copy_runtime(TARGET ${TARGET_NAME}
    PROBE_SCRIPTS_DIR "${CMAKE_SOURCE_DIR}/tests/ui")
