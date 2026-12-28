cmake_minimum_required(VERSION 3.28)
project(words LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1)
FetchContent_MakeAvailable(Catch2)

add_library(pieces words.cpp)

add_executable(words main.cpp)
target_link_libraries(words PRIVATE pieces)

add_executable(tests tests.cpp)
target_link_libraries(tests PRIVATE pieces Catch2::Catch2WithMain)

enable_testing()
add_test(NAME tests COMMAND tests)
