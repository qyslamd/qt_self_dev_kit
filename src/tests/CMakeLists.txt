add_executable(smoke_test smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE common)

# 测试产物不进 bin/，那是给人跑的
set_target_properties(smoke_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests")

add_test(NAME smoke_test COMMAND smoke_test)
