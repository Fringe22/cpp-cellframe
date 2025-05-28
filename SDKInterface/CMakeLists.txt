cmake_minimum_required(VERSION 3.16)

if(SDK_INTERFACE_INCLUDED)
    return()
endif()
set(SDK_INTERFACE_INCLUDED TRUE)

project(sdk-interface)

find_package(Qt6 COMPONENTS Core Gui Network Core5Compat REQUIRED)

add_library(${PROJECT_NAME} STATIC)

file(GLOB_RECURSE SOURCES
    *.cpp
)

file(GLOB_RECURSE HEADERS
    *.h
)

list(FILTER ALL_SOURCES EXCLUDE REGEX "Test/.*")
list(FILTER ALL_HEADERS EXCLUDE REGEX "Test/.*")

target_sources(${PROJECT_NAME} PRIVATE ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) 

target_link_libraries(${PROJECT_NAME}
    PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Core5Compat
    dap_core
    dap_crypto
    cellframe-node-interface
    dap-types
    cellframe-ui-appservice
    dap_compose
    z
) 

enable_testing()
