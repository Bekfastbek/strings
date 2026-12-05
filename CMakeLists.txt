cmake_minimum_required(VERSION 3.28)
project(strings)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-O3 -stdlib=libc++)
add_link_options(-stdlib=libc++)

add_executable(strings strings.cpp)