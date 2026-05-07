cmake_minimum_required(VERSION 3.10)

project(EffectiveMobile)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(EffectiveMobile EffectiveMobile.cpp)

if(MSVC)
    add_compile_options(/utf-8)
endif()
