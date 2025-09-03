cmake_minimum_required(VERSION 3.16)
project(Ras2Client LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Qt 自动生成
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt6 路径
set(Qt6_DIR "/home/liulei/DATA/qt6/6.9.2/gcc_64/lib/cmake/Qt6")
list(APPEND CMAKE_PREFIX_PATH ${Qt6_DIR})

# 查找 Qt6 库
find_package(Qt6 REQUIRED COMPONENTS 
    Core Gui Widgets Qml Quick QuickControls2 
    WebEngineQuick WebChannel Multimedia
)

# 第三方库
find_package(yaml-cpp REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(eclipse-paho-mqtt-c REQUIRED)
# find_package(CURL REQUIRED) 
find_package(OpenSSL REQUIRED)
find_package(readerwriterqueue REQUIRED)
find_package(ffmpeg REQUIRED)
find_package(fmt REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(protobuf CONFIG REQUIRED)

# protobuf
file(GLOB PROTO_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*/*.proto")
protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})
add_library(ras_proto ${PROTO_SRCS})
target_include_directories(ras_proto PUBLIC ${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ras_proto PUBLIC protobuf::protobuf)

# 日志模块
add_library(ras_log)
target_sources(ras_log PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/common/logger/spdlog_worker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/logger/spdlogger.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/logger/logger_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/logger/logger.cpp
)
target_link_libraries(ras_log PUBLIC spdlog::spdlog fmt::fmt)

# 时间模块
add_library(ras_timmer)
target_sources(ras_timmer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/common/timer/chrono_data_clock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/timer/clock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/timer/time.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/timer/timer.cpp
)

# g29 模块
add_library(ras_g29)
target_sources(ras_g29 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/ras_g29/src/g29.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ras_g29/src/g29.event.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ras_g29/src/g29.state.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ras_g29/hid/hid.c
)
target_link_libraries(ras_g29 PUBLIC pthread udev)

# mqtt 模块
add_library(ras_mqtt)
target_sources(ras_mqtt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ras_mqtt/ras_mqtt_client.cpp)
target_link_libraries(ras_mqtt PUBLIC eclipse-paho-mqtt-c::paho-mqtt3as-static ras_log)

# rtc 模块
add_library(ras_rtc)
target_sources(ras_rtc PRIVATE
    ${CMAKE_SOURCE_DIR}/native_sdk/rtc_sdk/Wrapper/decoder.cc
    ${CMAKE_SOURCE_DIR}/native_sdk/rtc_sdk/Wrapper/util.cc
    ${CMAKE_SOURCE_DIR}/native_sdk/rtc_sdk/Wrapper/rtc_client.cc
)
target_link_libraries(ras_rtc PUBLIC 
    ras_proto
    ffmpeg::ffmpeg
    yaml-cpp::yaml-cpp
    AliRtcCentralEngine)

# 可执行文件
add_executable(${PROJECT_NAME}
    ${CMAKE_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/UI/video_manage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/UI/bridge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/UI/video_frame_provider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/UI/qml.qrc
)

# 链接 Qt6 + 本地库
target_link_libraries(${PROJECT_NAME} PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::WebEngineQuick
    Qt6::WebChannel
    Qt6::Multimedia

    nlohmann_json::nlohmann_json
    openssl::openssl
    ras_proto
    ras_log
    ras_timmer
    ras_g29
    ras_rtc
    ras_mqtt
)
