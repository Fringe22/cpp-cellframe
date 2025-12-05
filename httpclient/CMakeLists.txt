cmake_minimum_required(VERSION 3.10)
project(httpclient)

set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Find dependencies
find_package(Qt6 COMPONENTS Core REQUIRED)

# Project sources (explicitly listed to avoid including tests)
set(SOURCES
    HttpClient.cpp
)

set(HEADERS
    HttpClient.h
)

# Create library
add_library(${PROJECT_NAME} STATIC ${SOURCES} ${HEADERS})

# Set C++ standard for this target only (not globally)
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Get dap-sdk directories
add_definitions(-DDAP_SDK_USED)

if(NOT DEFINED DAP_SDK_HEADERS_PATH)
    set(DAP_SDK_HEADERS_PATH ${CMAKE_SOURCE_DIR}/cellframe-sdk)
endif()

# Include dap-sdk headers - updated with correct paths
target_include_directories(${PROJECT_NAME} PUBLIC
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/core/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/net/client/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/net/common/http/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/io/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/crypto/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/3rdparty/uthash/src
)

# Qt6 linking
target_link_libraries(${PROJECT_NAME} PUBLIC Qt6::Core)

# Link with correct dap-sdk libraries
target_link_libraries(${PROJECT_NAME} PUBLIC
    dap_core
    dap_crypto
    dap_client      # This contains dap_client_http functionality
    dap_http_common # This contains HTTP header functionality
    dap_io
)

# System libraries that may be needed
if(UNIX AND NOT APPLE AND NOT ANDROID)
    target_link_libraries(${PROJECT_NAME} PUBLIC pthread rt)
endif()

# Export headers
target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

# Add tests if enabled and not on iOS
if(NOT IOS AND WALLET_TEST_ENABLED)
    # Check if HttpClient tests should be built based on TEST_GROUPS
    if("${TEST_GROUPS}" STREQUAL "all")
        set(ENABLE_HTTPCLIENT ON)
    else()
        string(FIND "${TEST_GROUPS}" "HttpClient" HTTPCLIENT_FOUND)
        if(NOT ${HTTPCLIENT_FOUND} EQUAL -1)
            set(ENABLE_HTTPCLIENT ON)
        endif()
    endif()

    if(ENABLE_HTTPCLIENT AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Test")
        message(STATUS "Adding HttpClient tests")
        add_subdirectory(Test HttpClient_Test_build)
    endif()
endif()
