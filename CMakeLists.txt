cmake_minimum_required(VERSION 3.10)
project(addTask LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(COMPILER_NAME "g++")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(COMPILER_NAME "clang++")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "NVHPC")
    set(COMPILER_NAME "nvc++")
else()
    message(FATAL_ERROR "Unsupported compiler: ${CMAKE_CXX_COMPILER_ID}")
endif()

if(NOT CMAKE_CXX_FLAGS)
    set(CMAKE_CXX_FLAGS -O2)
endif()

find_package(Threads REQUIRED)

set(OUTPUT_DIR ${CMAKE_BINARY_DIR}/bin/${COMPILER_NAME})
file(MAKE_DIRECTORY ${OUTPUT_DIR})

file(GLOB SOURCES "*.cpp")

foreach(SRC ${SOURCES})
    get_filename_component(EXE_NAME ${SRC} NAME_WE)
    add_executable(${EXE_NAME} ${SRC})
    target_link_libraries(${EXE_NAME} PRIVATE Threads::Threads)
    set_target_properties(${EXE_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIR})
    target_compile_features(${EXE_NAME} PRIVATE cxx_std_20)
endforeach()
