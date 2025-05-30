cmake_minimum_required(VERSION 3.16)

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
