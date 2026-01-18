cmake_minimum_required(VERSION 3.21)

project(bt_receiver LANGUAGES CXX)

add_executable(bt_receiver
    "main.cpp"
    "server.cpp" 
    "audio/playback.cpp"
)

target_compile_features(bt_receiver PRIVATE cxx_std_20)

target_include_directories(bt_receiver PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/miniaudio
    ${CMAKE_SOURCE_DIR}/third_party/opus/include
)

target_link_libraries(bt_receiver
    PRIVATE
        Ws2_32
        Bthprops
        ${CMAKE_SOURCE_DIR}/third_party/opus/bin/opus.lib
)

if (NOT WIN32)
    message(FATAL_ERROR "Bluetooth RFCOMM receiver supports Windows only")
endif()
