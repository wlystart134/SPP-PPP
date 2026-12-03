set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0") # -g 生成调试符号，-O0 关闭所有优化！

set(CMAKE_C_COMPILER "D:/abc/x86_64-14.2.0-release-posix-seh-msvcrt-rt_v12-rev0/mingw64/bin/gcc.exe")
set(CMAKE_CXX_COMPILER "D:/abc/x86_64-14.2.0-release-posix-seh-msvcrt-rt_v12-rev0/mingw64/bin/g++.exe")

cmake_minimum_required(VERSION 3.16)
project(spp)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -O2 -fexec-charset=GBK")
file(GLOB SRC_LIST "*.cpp")
list(REMOVE_ITEM SRC_LIST "${CMAKE_SOURCE_DIR}/text.cpp")   # text.cpp 有自己的 main(),从 spp 目标里排除,避免重复定义;
add_executable(spp ${SRC_LIST})
