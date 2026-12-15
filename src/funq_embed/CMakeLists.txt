# 内嵌版 funq 测试服务端：直接编进主程序，不再走 DLL 注入。
#
# 只编服务端本体（协议、JSON、对象路径、pick、回放），不编平台的注入器——
# 注入器是 DllMain 那条路，这里由 main() 显式启动。
set(FUNQ_SERVER_DIR "${CMAKE_SOURCE_DIR}/3rdparty/funq-master/server/libFunq")

set(FUNQ_EMBED_SOURCES
    funq_embed.cpp
    funq_embed.h

    ${FUNQ_SERVER_DIR}/delayedresponse.cpp
    ${FUNQ_SERVER_DIR}/delayedresponse.h
    ${FUNQ_SERVER_DIR}/dragndropresponse.cpp
    ${FUNQ_SERVER_DIR}/dragndropresponse.h
    ${FUNQ_SERVER_DIR}/funq.cpp
    ${FUNQ_SERVER_DIR}/funq.h
    ${FUNQ_SERVER_DIR}/json.cpp
    ${FUNQ_SERVER_DIR}/json.h
    ${FUNQ_SERVER_DIR}/jsonclient.cpp
    ${FUNQ_SERVER_DIR}/jsonclient.h
    ${FUNQ_SERVER_DIR}/objectpath.cpp
    ${FUNQ_SERVER_DIR}/objectpath.h
    ${FUNQ_SERVER_DIR}/pick.cpp
    ${FUNQ_SERVER_DIR}/pick.h
    ${FUNQ_SERVER_DIR}/player.cpp
    ${FUNQ_SERVER_DIR}/protocole.cpp
    ${FUNQ_SERVER_DIR}/protocole.h
    ${FUNQ_SERVER_DIR}/shortcutresponse.cpp
    ${FUNQ_SERVER_DIR}/shortcutresponse.h
)

add_library(funq_embed STATIC ${FUNQ_EMBED_SOURCES})
add_library(funq::embed ALIAS funq_embed)

set_target_properties(funq_embed PROPERTIES AUTOMOC ON)
target_include_directories(funq_embed PUBLIC ${FUNQ_SERVER_DIR})

# QtTest 是服务端自己用的：点击/按键都靠 QTest 模拟，不碰真实鼠标
target_link_libraries(funq_embed PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Network
    Qt5::Test
)

if(MSVC)
    # 第三方源码，不参与我们的告警洁癖
    target_compile_options(funq_embed PRIVATE /W3 /WX- /EHsc)
endif()
