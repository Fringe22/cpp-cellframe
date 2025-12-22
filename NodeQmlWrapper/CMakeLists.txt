cmake_minimum_required(VERSION 3.16)
project(dap-node-qml-wrapper)

# Include guard
if(TARGET ${PROJECT_NAME})
    return()
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Qml Concurrent)

add_library(${PROJECT_NAME} STATIC
    CellframeNodeQmlWrapper.cpp
    CellframeNodeQmlWrapper.h
)

target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    Qt6::Core
    Qt6::Qml
    Qt6::Concurrent
    cellframe-node-interface
    dap-node-globals
)







