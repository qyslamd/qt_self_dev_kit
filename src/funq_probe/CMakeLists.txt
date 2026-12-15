add_library(funq_probe STATIC
    probe_spec.h
    probe_runner.cpp
    probe_runner.h
    probe_hud.cpp
    probe_hud.h
)

set_target_properties(funq_probe PROPERTIES AUTOMOC ON)

target_include_directories(funq_probe PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(funq_probe PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
)

if(MSVC)
    target_compile_options(funq_probe PRIVATE /W4 /WX- /EHsc)
endif()
