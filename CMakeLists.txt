cmake_minimum_required(VERSION 3.16)
project(noregrets CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O3")
add_compile_options(-Wall -Wextra -Wpedantic)

add_executable(rps apps/rps.cpp)
add_executable(kuhn_cfr apps/kuhn_cfr.cpp)
add_executable(kuhn_n apps/kuhn_n.cpp)
