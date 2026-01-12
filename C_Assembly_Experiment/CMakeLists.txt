cmake_minimum_required(VERSION 3.16)
project(SimpleSQL C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(simple_db_new simple_db_new.c)
if(WIN32)
  add_definitions(-D_WIN32)
endif()

