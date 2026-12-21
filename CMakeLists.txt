cmake_minimum_required(VERSION 3.22.1)
project(5xisTrick LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(5xis SHARED
    libmain.cpp
    injector.cpp
    backend.cpp
)

target_include_directories(5xis PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_options(5xis PRIVATE
    -O2
    -fvisibility=hidden
    -ffunction-sections
    -fdata-sections
    -Wall
)

target_link_libraries(5xis
    log
    android
    dl
)

set_target_properties(5xis PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)
