# DapTypes unit tests
# Tests Dap::Coin, DapExpConvert

find_package(Qt6 COMPONENTS Core Test Core5Compat REQUIRED)

file(GLOB DAPTYPES_UNIT_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*_test.cpp")

foreach(test_src ${DAPTYPES_UNIT_TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)
    set(test_target "daptypes_${test_name}")

    add_executable(${test_target} ${test_src})

    target_link_libraries(${test_target} PRIVATE
        Qt6::Core
        Qt6::Test
        Qt6::Core5Compat
        dap-types
    )

    target_include_directories(${test_target} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../..
    )

    set_target_properties(${test_target} PROPERTIES
        AUTOMOC ON
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )

    add_test(NAME ${test_target} COMMAND ${test_target})
    set_tests_properties(${test_target} PROPERTIES LABELS "daptypes;unit")
    if(COMMAND register_test_target)
        register_test_target(${test_target})
    endif()
endforeach()
