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

target_include_directories(${PROJECT_NAME} PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../fs
) 

# Qt Core is required for Qt container and JSON types used in headers
find_package(Qt6 REQUIRED COMPONENTS Core)

target_link_libraries(${PROJECT_NAME}
    PUBLIC
    cellframe-node-interface
    dap-wallet-helpers
    PRIVATE
    dap_core
    dap_crypto
    dap-types
    dap_compose
    z
    Qt6::Core
) 

# Set C++17 standard for this interface
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Add tests conditionally (mirror HttpClient pattern)
if(NOT IOS AND WALLET_TEST_ENABLED)
    # Check if SDKInterface tests should be built based on TEST_GROUPS
    if("${TEST_GROUPS}" STREQUAL "all")
        set(ENABLE_SDKINTERFACE ON)
    else()
        string(FIND "${TEST_GROUPS}" "SDKInterface" SDKINTERFACE_FOUND)
        if(NOT ${SDKINTERFACE_FOUND} EQUAL -1)
            set(ENABLE_SDKINTERFACE ON)
        endif()
    endif()

    if(ENABLE_SDKINTERFACE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Test")
        message(STATUS "Adding SDKInterface tests")
        add_subdirectory(Test SDKInterface_Test_build)
    endif()
endif()
