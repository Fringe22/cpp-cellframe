cmake_minimum_required(VERSION 3.10)
project(httpclient)

set(SOURCES
    HttpClient.cpp
)

set(HEADERS
    HttpClient.h
)

add_library(${PROJECT_NAME} STATIC ${SOURCES} ${HEADERS})

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

add_definitions(-DDAP_SDK_USED)

if(NOT DEFINED DAP_SDK_HEADERS_PATH)
    set(DAP_SDK_HEADERS_PATH ${CMAKE_SOURCE_DIR}/cellframe-sdk)
endif()

target_include_directories(${PROJECT_NAME} PUBLIC
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/core/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/net/client/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/net/common/http/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/io/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/crypto/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/3rdparty/uthash/src
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    dap_core
    dap_crypto
    dap_client
    dap_http_common
    dap_io
)

if(UNIX AND NOT APPLE AND NOT ANDROID)
    target_link_libraries(${PROJECT_NAME} PUBLIC pthread rt)
endif()

target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

if(NOT IOS AND WALLET_TEST_ENABLED)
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
