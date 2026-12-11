# 公共模块 → 产品目标 → 测试
add_subdirectory(common)
add_subdirectory(app)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
