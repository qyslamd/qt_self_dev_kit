#===============================================================================
# configure_run_script(<输出文件名>)
#
# 在 bin/ 下生成 <输出文件名>.bat，内容：拼 PATH → cd 到 bin → 启动
# <TARGET_NAME>.exe → 透传参数。可在 IDE 里直接指向它，省掉每次配环境变量。
#
# 调用者需在当前作用域先 set(TARGET_NAME <exe 目标名>)，
# 可选 set(EXTRA_PATH_DIRS <DLL 所在目录，分号分隔>)。
#===============================================================================

macro(configure_run_script output_basename)
    if(NOT WIN32)
        return()
    endif()

    if(NOT DEFINED TARGET_NAME)
        message(FATAL_ERROR
            "configure_run_script(${output_basename})：调用前需 set(TARGET_NAME <exe 目标名>)")
    endif()

    if(NOT DEFINED EXTRA_PATH_DIRS)
        set(EXTRA_PATH_DIRS "")
    endif()

    # 没有额外目录就整行不生成，不留一条永远不成立的分支
    if(EXTRA_PATH_DIRS)
        set(EXTRA_PATH_LINE "set \"PATH=${EXTRA_PATH_DIRS};%PATH%\"")
    else()
        set(EXTRA_PATH_LINE "")
    endif()

    set(APP_EXE_NAME "${TARGET_NAME}")
    file(TO_NATIVE_PATH "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}" RUN_DIR)

    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/template/run_app.bat.in"
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${output_basename}.bat"
        @ONLY)

    unset(RUN_DIR)
    unset(APP_EXE_NAME)
    unset(EXTRA_PATH_LINE)
endmacro()
