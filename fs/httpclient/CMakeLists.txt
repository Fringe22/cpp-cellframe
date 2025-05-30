cmake_minimum_required(VERSION 3.10)
project(httpclient)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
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
