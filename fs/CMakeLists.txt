cmake_minimum_required(VERSION 3.16)
project(dap-ui-fs)

# Include guard
if(TARGET ${PROJECT_NAME})
    return()
endif()

# Qt is only needed for the fallback filesystem implementation (USE_QT_FILESYSTEM)
if(USE_QT_FILESYSTEM)
    find_package(Qt6 COMPONENTS Core REQUIRED)
endif()

# Create fs library
add_library(${PROJECT_NAME} STATIC)

# Add source files, excluding Test directories
file(GLOB_RECURSE SOURCES
    "*.cpp"
)
file(GLOB_RECURSE HEADERS
    "*.h"
)

# Filter out Test directory files
list(FILTER SOURCES EXCLUDE REGEX "Test/.*")
list(FILTER HEADERS EXCLUDE REGEX "Test/.*")

# Add sources to the library
target_sources(${PROJECT_NAME} PRIVATE ${SOURCES} ${HEADERS})

# Add subdirectories for components, excluding Test directory
file(GLOB SUBDIRS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *)
foreach(SUBDIR ${SUBDIRS})
    if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${SUBDIR} AND NOT ${SUBDIR} STREQUAL "Test")
        add_subdirectory(${SUBDIR})
    endif()
endforeach()

# Set include directories for the library
target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/core/include
    ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/net/client/include
    ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/net/common/http/include
    ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/io/include
    ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/crypto/include
    ${CMAKE_SOURCE_DIR}/cellframe-sdk/dap-sdk/3rdparty/uthash/src
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PUBLIC
    dap_core
    dap_client
    dap_http_common
    z
)

if(USE_QT_FILESYSTEM)
    target_link_libraries(${PROJECT_NAME} PUBLIC Qt6::Core)
    target_compile_definitions(${PROJECT_NAME} PUBLIC USE_QT_FILESYSTEM)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        AUTOMOC_MOC_OPTIONS "-nw"
        AUTOMOC_EXECUTABLE_ONLY ON
    )
endif()
