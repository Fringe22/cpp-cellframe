cmake_minimum_required(VERSION 3.16)

# Include guard
if(SDK_INTERFACE_TEST_INCLUDED)
    return()
endif()
set(SDK_INTERFACE_TEST_INCLUDED TRUE)

if(NOT IOS AND WALLET_TEST_ENABLED)
    find_package(Qt6 COMPONENTS Core Test Network Core5Compat REQUIRED)

    set(CMAKE_BUILD_TYPE Debug)
    add_compile_options(-g)

    get_filename_component(PARENT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
    get_filename_component(MODULE_NAME ${PARENT_DIR} NAME)

    message(STATUS "Module name: ${MODULE_NAME}")

    # Find common files (excluding test_*.cpp and test_*.h)
    file(GLOB_RECURSE COMMON_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/../Dap*.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../Dap*.h
    )

    # Create common test library
    set(TEST_LIB_NAME "test_${MODULE_NAME}")
    add_library(${TEST_LIB_NAME} STATIC ${COMMON_SOURCES})

    target_link_libraries(${TEST_LIB_NAME}
        PUBLIC
        Qt6::Core
        Qt6::Test
        Qt6::Network
        Qt6::Core5Compat
        dap_core
        dap_crypto
        cellframe-node-interface
        dap-types
        cellframe-ui-appservice
        dap_compose
        z
    )

    target_include_directories(${TEST_LIB_NAME}
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
    )

    set_target_properties(${TEST_LIB_NAME} PROPERTIES
        AUTOMOC ON
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )

    # Create test executables
    file(GLOB TEST_HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.h)

    foreach(TEST_HEADER ${TEST_HEADERS})
        get_filename_component(TEST_NAME ${TEST_HEADER} NAME_WE)
        string(REGEX REPLACE "^test_" "" CLEAN_TEST_NAME ${TEST_NAME})

        set(TEST_TARGET_NAME "${TEST_LIB_NAME}_${CLEAN_TEST_NAME}")

        if(NOT TARGET ${TEST_TARGET_NAME})
            get_filename_component(TEST_DIR ${TEST_HEADER} DIRECTORY)
            set(TEST_SOURCE "${TEST_DIR}/${TEST_NAME}.cpp")

            if(NOT EXISTS ${TEST_SOURCE})
                message(WARNING "Source file not found: ${TEST_SOURCE}")
                continue()
            endif()

            add_executable(${TEST_TARGET_NAME}
                ${TEST_HEADER}
                ${TEST_SOURCE}
            )

            target_link_libraries(${TEST_TARGET_NAME}
                PRIVATE
                ${TEST_LIB_NAME}
            )

            target_include_directories(${TEST_TARGET_NAME}
                PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}
                ${CMAKE_SOURCE_DIR}
                ${CMAKE_CURRENT_SOURCE_DIR}/..
            )

            add_test(NAME "${CLEAN_TEST_NAME}" COMMAND ${TEST_TARGET_NAME})

            set_target_properties(${TEST_TARGET_NAME} PROPERTIES
                FOLDER "Tests/SDKInterface"
                AUTOMOC ON
                CXX_STANDARD 17
                CXX_STANDARD_REQUIRED ON
            )
        endif()
    endforeach()
endif()

