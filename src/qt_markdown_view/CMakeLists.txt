set(QT_MARKDOWN_VIEW_SOURCES
    html_escape.cpp
    html_escape.h
    markdown_render_context.cpp
    markdown_render_context.h
    markdown_render_context_internal.h
    markdown_theme.cpp
    markdown_theme.h
    markdown_types.h
    qt_markdown_view.cpp
    qt_markdown_view.h
    mdhtml_c_client.cpp
    mdhtml_c_client.h
    mermaid_svg_cleanup.cpp
    mermaid_svg_cleanup.h
    qt_md_font_metrics.cpp
    qt_md_font_metrics.h
    render_cache.cpp
    render_cache.h
    render_diagnostics.cpp
    render_diagnostics.h
    render_keys.cpp
    render_keys.h
    svg_rasterizer.cpp
    svg_rasterizer.h)

find_package(Threads REQUIRED)

add_library(qt_markdown_view STATIC ${QT_MARKDOWN_VIEW_SOURCES})

target_include_directories(qt_markdown_view PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}")

set(_qt_markdown_view_libs
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Core
    Threads::Threads
    PRIVATE
    qlitehtml
    qlitemd::mdhtml_c
    Qt${QT_VERSION_MAJOR}::Svg)

option(QLITEMD_QT_ENABLE_RESVG "Use resvg when the core SDK provides it" ON)
if(QLITEMD_QT_ENABLE_RESVG AND TARGET qlitemd::resvg)
    target_compile_definitions(qt_markdown_view PRIVATE QLITEMD_QT_HAS_RESVG=1)
    list(APPEND _qt_markdown_view_libs qlitemd::resvg)
endif()

target_link_libraries(qt_markdown_view PUBLIC ${_qt_markdown_view_libs})

if(MSVC)
    target_compile_options(qt_markdown_view PRIVATE /EHsc)
    target_link_options(qt_markdown_view INTERFACE "/STACK:33554432")
endif()
