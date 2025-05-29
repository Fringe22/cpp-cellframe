cmake_minimum_required(VERSION 3.10)
project(httpclient)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Find dependencies
find_package(Qt6 COMPONENTS Core REQUIRED)

# Project sources
file(GLOB_RECURSE SOURCES
    *.cpp
)

file(GLOB_RECURSE HEADERS
    *.h
)

file(GLOB_RECURSE DOCS
    *.md
)

# Create library
add_library(${PROJECT_NAME} STATIC ${SOURCES} ${HEADERS} ${DOCS})
source_group("Docs" FILES ${DOCS})

# Get dap-sdk directories
add_definitions(-DDAP_SDK_USED)

if(NOT DEFINED DAP_SDK_HEADERS_PATH)
    set(DAP_SDK_HEADERS_PATH ${CMAKE_SOURCE_DIR}/cellframe-sdk)
endif()

# Include dap-sdk headers
target_include_directories(${PROJECT_NAME} PUBLIC
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/core/include
    ${DAP_SDK_HEADERS_PATH}/dap-sdk/net/client/include
)

# Link Qt and dap-sdk libraries
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    dap_core
    dap_crypto
    dap_client
)

# Option to build regression test
option(BUILD_HTTP_CLIENT_TEST "Build HTTP client regression test" ON)
option(RUN_HTTP_CLIENT_TEST_ON_BUILD "Run HTTP client test during build" OFF)

if(BUILD_HTTP_CLIENT_TEST)
    # Enable testing for CTest
    include(CTest)
    enable_testing()

    # Additional Qt components needed for test
    find_package(Qt6 COMPONENTS Network REQUIRED)

    # Test executable
    add_executable(http_client_test
        HttpClientTest.cpp
    )

    # Link the test with the library and Qt
    target_link_libraries(http_client_test
        ${PROJECT_NAME}
        Qt6::Core
        Qt6::Network
    )

    # Register test with CTest
    add_test(NAME HttpClientTest COMMAND http_client_test)
    
    # Set test properties
    set_tests_properties(HttpClientTest PROPERTIES TIMEOUT 10)

    # Install test
    install(TARGETS http_client_test
        RUNTIME DESTINATION bin
    )
    
    # Optionally run test automatically during build
    if(RUN_HTTP_CLIENT_TEST_ON_BUILD)
        add_custom_command(
            TARGET http_client_test
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E echo "=========== RUNNING HTTP CLIENT TEST LOCALLY ==========="
            COMMAND http_client_test
            COMMAND ${CMAKE_COMMAND} -E echo "=========== HTTP CLIENT TEST LOCALLY COMPLETED ==========="
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            COMMENT "Running HttpClient regression test locally..."
        )
    endif()

    # Add a custom target to run the test manually (but not during main build)
    add_custom_target(run_http_client_test
        COMMAND ${CMAKE_COMMAND} -E echo "=========== RUNNING HTTP CLIENT TEST MANUALLY ==========="
        COMMAND http_client_test
        COMMAND ${CMAKE_COMMAND} -E echo "=========== HTTP CLIENT TEST MANUALLY COMPLETED ==========="
        DEPENDS http_client_test
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "Running HttpClient regression test manually..."
    )
endif()
