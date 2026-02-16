cmake_minimum_required(VERSION 3.16)

if(DAP_TYPES_INCLUDED)
    return()
endif()
set(DAP_TYPES_INCLUDED TRUE)

project(dap-types)
add_library(${PROJECT_NAME} STATIC)

file(GLOB_RECURSE SOURCES
    *.cpp
)

file(GLOB_RECURSE HEADERS
    *.h
)

list(FILTER SOURCES EXCLUDE REGEX "Test/.*")
list(FILTER HEADERS EXCLUDE REGEX "Test/.*")

target_sources(${PROJECT_NAME} PRIVATE ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) 

target_link_libraries(${PROJECT_NAME} PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Core5Compat
    dap_chain_common
)

if(NOT IOS AND TESTS_ENABLED AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Test")
    message(STATUS "Adding DapTypes tests")
    add_subdirectory(Test DapTypes_Test_build)
endif()
