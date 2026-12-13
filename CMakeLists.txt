cmake_minimum_required(VERSION 3.22)

project(SweetDreamLand LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(sweet_dream_land src/main.c)
