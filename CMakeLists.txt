cmake_minimum_required(VERSION 3.16)

project(threadpool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(threadpool STATIC
    threadpool.cpp
)

target_include_directories(threadpool
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(main
    main.cpp
)

target_link_libraries(main
    PRIVATE
        threadpool
)
