cmake_minimum_required(VERSION 3.12)
project(dap_json)

add_definitions("-D_GNU_SOURCE")

# Reference-only mode: disable SIMD codegen (dap_tpl not available)
add_definitions("-DDAP_JSON_NO_SIMD")

# Local deps from new dap_core (dap_arena, dap_cpu_arch, dap_cpu_detect, dap_string_pool)
file(GLOB DEPS_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/../deps/src/*.c)

# Collect JSON module sources and headers
file(GLOB JSON_HEADERS include/*.h)
file(GLOB JSON_INTERNAL_HEADERS include/internal/*.h)
file(GLOB JSON_SRCS src/*.c)
file(GLOB JSON_STAGE1_SRCS src/stage1/*.c)
file(GLOB JSON_STAGE2_SRCS src/stage2/*.c src/stage2/string/*.c src/stage2/number/*.c)
file(GLOB JSON_TAPE_SRCS src/tape/*.c)

# Reference-only build (no SIMD codegen - dap_tpl not available yet)
# SIMD optimization will be enabled when dap_core is updated
set(JSON_ALL_SRCS
    ${JSON_SRCS}
    ${JSON_STAGE1_SRCS}
    ${JSON_STAGE2_SRCS}
    ${JSON_TAPE_SRCS}
    ${DEPS_SRCS}
)

add_library(${PROJECT_NAME} STATIC ${JSON_ALL_SRCS})

# Include directories
target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../deps/include
)

# Dependencies - json depends on dap_core from cellframe-sdk
target_link_libraries(${PROJECT_NAME} PUBLIC dap_core)

# Installation
if(INSTALL_DAP_SDK)
    set_target_properties(${PROJECT_NAME} PROPERTIES PUBLIC_HEADER "${JSON_HEADERS}")
    INSTALL(TARGETS ${PROJECT_NAME}
        LIBRARY DESTINATION lib/dap/json
        ARCHIVE DESTINATION lib/dap/json
        PUBLIC_HEADER DESTINATION include/dap/json/
    )
endif()
