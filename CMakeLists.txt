cmake_minimum_required(VERSION 3.17)
project(Ras2)

include_directories(Ras2 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/logger
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ras_mqtt
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common
    ${CMAKE_CURRENT_SOURCE_DIR}/src/UI
    ${CMAKE_CURRENT_SOURCE_DIR}/native_sdk/rtc_sdk/Wrapper
    ${CMAKE_CURRENT_SOURCE_DIR}/native_sdk/rtc_sdk/Release/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ras_g29/src/
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ras_g29/hid/

)

link_directories( 
    ${CMAKE_CURRENT_SOURCE_DIR}/native_sdk/rtc_sdk/Release/lib
)

add_subdirectory(src)
