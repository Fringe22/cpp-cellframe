cmake_minimum_required(VERSION 3.16)
project(dap-node-globals)

# Include guard
if(TARGET ${PROJECT_NAME})
    return()
endif()

find_package(Qt6 REQUIRED COMPONENTS Core)

add_library(${PROJECT_NAME} STATIC
    NodeGlobals.cpp
    NodeGlobals.h
)

target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/cellframe-ui-sdk/wallet
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    Qt6::Core
    dap-wallet-helpers
)







