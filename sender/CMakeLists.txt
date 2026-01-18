cmake_minimum_required(VERSION 3.21)

project(bt_sender LANGUAGES CXX)

add_executable(bt_sender
    "main.cpp"
    "client.cpp"
    "discovery.cpp"
    "audio/capture.cpp"
 "audio/encoder.h" "audio/encoder.cpp")

target_compile_features(bt_sender PRIVATE cxx_std_20)

target_include_directories(bt_sender PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/miniaudio
    ${CMAKE_SOURCE_DIR}/third_party/opus/include
)

target_link_libraries(bt_sender
    PRIVATE
        Ws2_32
        Bthprops
        ${CMAKE_SOURCE_DIR}/third_party/opus/bin/opus.lib
)


# Windows-only safety
if (NOT WIN32)
    message(FATAL_ERROR "Bluetooth RFCOMM sender supports Windows only")
endif()
