cmake_minimum_required(VERSION 3.21)
project(bt_audio LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(sender)
add_subdirectory(receiver)
