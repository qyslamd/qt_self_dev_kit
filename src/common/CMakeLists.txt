add_library(common STATIC common.cpp)

target_include_directories(common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(common PRIVATE APP_VERSION="${PROJECT_VERSION}")
