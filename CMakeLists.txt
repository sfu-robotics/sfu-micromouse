cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(micromouse C CXX ASM)

pico_sdk_init()

add_subdirectory(src)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
