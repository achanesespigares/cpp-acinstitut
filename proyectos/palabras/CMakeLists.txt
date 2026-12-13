cmake_minimum_required(VERSION 3.28)
project(palabras LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1)
FetchContent_MakeAvailable(Catch2)

add_library(piezas palabras.cpp)

add_executable(palabras main.cpp)
target_link_libraries(palabras PRIVATE piezas)

add_executable(pruebas pruebas.cpp)
target_link_libraries(pruebas PRIVATE piezas Catch2::Catch2WithMain)

enable_testing()
add_test(NAME pruebas COMMAND pruebas)
