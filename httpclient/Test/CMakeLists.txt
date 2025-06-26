cmake_minimum_required(VERSION 3.16)

# Include guard
if(HTTP_CLIENT_TEST_INCLUDED)
    return()
endif()
set(HTTP_CLIENT_TEST_INCLUDED TRUE)

# Only build tests if not on iOS and tests are enabled
if(NOT IOS AND WALLET_TEST_ENABLED)
    # Check if HttpClient tests should be built based on TEST_GROUPS
    set(ENABLE_HTTPCLIENT OFF)
    if("${TEST_GROUPS}" STREQUAL "all")
        set(ENABLE_HTTPCLIENT ON)
    else()
        string(FIND "${TEST_GROUPS}" "HttpClient" HTTPCLIENT_FOUND)
        if(NOT ${HTTPCLIENT_FOUND} EQUAL -1)
            set(ENABLE_HTTPCLIENT ON)
        endif()
    endif()

    if(ENABLE_HTTPCLIENT)
        # Find Qt packages
        find_package(Qt6 COMPONENTS Core Test Network Core5Compat REQUIRED)

        # Create test executable
        add_executable(test_http_client
            test_HttpClient.cpp
            test_HttpClient.h
        )

        # Set include directories
        target_include_directories(test_http_client PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/..
            ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/core/include
            ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/net/client/include
        )

        # Link libraries
        target_link_libraries(test_http_client PRIVATE
            Qt6::Core
            Qt6::Test
            Qt6::Network
            Qt6::Core5Compat
            dap_core
            dap_client
            httpclient
        )

        # Enable automoc for Qt
        set_target_properties(test_http_client PROPERTIES
            FOLDER "Tests/HttpClient"
            AUTOMOC ON
            AUTOMOC_EXECUTABLE_ONLY ON
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
        )

        # Add test to CTest
        add_test(NAME TestHttpClient COMMAND test_http_client)
        
        message(STATUS "Adding HttpClient tests")
    endif()
endif() 
