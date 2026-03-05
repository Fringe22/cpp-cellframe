cmake_minimum_required(VERSION 3.16)

if(NODE_INTERFACE_INCLUDED)
    return()
endif()
set(NODE_INTERFACE_INCLUDED TRUE)

project(cellframe-node-interface)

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
)

find_package(OpenSSL REQUIRED)

target_link_libraries(${PROJECT_NAME} PUBLIC
    dap-ui-fs
    dap-log-cpp
    dap-json-cpp
    httpclient
    OpenSSL::SSL
    OpenSSL::Crypto
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE ws2_32)
endif()
