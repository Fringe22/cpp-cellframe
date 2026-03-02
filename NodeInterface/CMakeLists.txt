cmake_minimum_required(VERSION 3.16)

if(NODE_INTERFACE_INCLUDED)
    return()
endif()
set(NODE_INTERFACE_INCLUDED TRUE)

project(cellframe-node-interface)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Core5Compat)

add_library(${PROJECT_NAME} STATIC)

file(GLOB_RECURSE SOURCES
    *.cpp
    *.cc
)

file(GLOB_RECURSE HEADERS
    *.h
)

target_sources(${PROJECT_NAME} PRIVATE ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../httpclient
    ${CMAKE_CURRENT_SOURCE_DIR}/../node_globals
) 

find_package(OpenSSL REQUIRED)

target_link_libraries(${PROJECT_NAME} PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Core5Compat
    Qt6::Network
    Qt6::Qml
    dap-ui-fs
    dap-node-globals
    httpclient
    OpenSSL::SSL
    OpenSSL::Crypto
)