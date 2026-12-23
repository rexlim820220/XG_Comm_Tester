cmake_minimum_required(VERSION 3.15)
project(XG_Comm_Tester LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(XG_Comm_Tester
    src/main.cpp
)

target_include_directories(XG_Comm_Tester PRIVATE src/)

if(WIN32)
    target_link_libraries(XG_Comm_Tester PRIVATE ws2_32)
    target_compile_options(XG_Comm_Tester PRIVATE /utf-8)
endif()
