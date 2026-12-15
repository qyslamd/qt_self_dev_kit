# 项目级库 → 产品目标 → 测试
add_subdirectory(funq_probe)
add_subdirectory(tour)
add_subdirectory(app)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
