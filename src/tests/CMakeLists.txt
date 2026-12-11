add_executable(smoke_test smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE common)

# gtest 单元测试：GTest::gtest_main 自带 main
add_executable(common_test common_test.cpp)
target_link_libraries(common_test PRIVATE common GTest::gtest_main)

# 测试产物不进 bin/，那是给人跑的
set_target_properties(smoke_test common_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests")

add_test(NAME smoke_test COMMAND smoke_test)
add_test(NAME common_test COMMAND common_test)
