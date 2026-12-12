# 选一个能跑 funq 探针的 Python 解释器。
#
# 优先 3rdparty 自带的 embed 版：32 位 Windows 只能跑 32 位程序，所以按目标
# 架构选 win32 / amd64 两份；都没有才退回系统 Python。都没有就返回空串，
# 调用方据此决定跳过测试或禁用一键演示。
function(resolve_funq_python out_var)
    set(_python "")
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(_bundled "${CMAKE_SOURCE_DIR}/3rdparty/python-3.8.8-embed-amd64/python.exe")
    else()
        set(_bundled "${CMAKE_SOURCE_DIR}/3rdparty/python-3.8.8-embed-win32/python.exe")
    endif()

    if(EXISTS "${_bundled}")
        set(_python "${_bundled}")
    else()
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            set(_python "${Python3_EXECUTABLE}")
        endif()
    endif()

    set(${out_var} "${_python}" PARENT_SCOPE)
endfunction()
