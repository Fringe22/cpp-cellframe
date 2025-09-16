cmake_minimum_required(VERSION 3.16)

if(SDK_INTERFACE_INCLUDED)
    return()
endif()
set(SDK_INTERFACE_INCLUDED TRUE)

project(sdk-interface)

add_library(${PROJECT_NAME} STATIC)

file(GLOB_RECURSE ALL_SOURCES
    *.cpp
)

file(GLOB_RECURSE ALL_HEADERS
    *.h
)

# Exclude test files from the main library
list(FILTER ALL_SOURCES EXCLUDE REGEX "Test/.*")
list(FILTER ALL_HEADERS EXCLUDE REGEX "Test/.*")

target_sources(${PROJECT_NAME} PRIVATE ${ALL_SOURCES} ${ALL_HEADERS})

target_include_directories(${PROJECT_NAME} 
    PUBLIC 
        ${CMAKE_CURRENT_SOURCE_DIR}
) 

target_link_libraries(${PROJECT_NAME}
    PRIVATE
    dap_core
    dap_crypto
    cellframe-node-interface
    dap-types
    cellframe-ui-appservice
    dap_compose
    z
) 

# Set C++17 standard for this interface
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Add Test subdirectory if it exists
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Test/CMakeLists.txt")
    add_subdirectory(Test)
endif()

enable_testing()
