cmake_minimum_required(VERSION 3.10)
project(ZrudCode VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(zrudc
    compiler/src/main.cpp
    compiler/src/lexer.cpp
    compiler/src/parser.cpp
    compiler/src/codegen.cpp
    compiler/src/elf_writer.cpp
)

target_include_directories(zrudc PRIVATE compiler/include)

if(MSVC)
    target_compile_options(zrudc PRIVATE /W4 /O2)
else()
    target_compile_options(zrudc PRIVATE
        -Wall -Wextra -Werror
        -Wpedantic -Wconversion -Wsign-conversion
        -Wshadow -Wnon-virtual-dtor -Wold-style-cast
        -Wcast-align -Wunused -Woverloaded-virtual
        -fno-omit-frame-pointer
        -O2
    )
endif()
