cmake_minimum_required(VERSION 3.10)
project(ReactNativeInstalledApps LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Source files
set(SOURCES
    InstalledAppsModule.cpp
)

set(HEADERS
    InstalledAppsModule.h
)

# Create shared library
add_library(${PROJECT_NAME} SHARED ${SOURCES} ${HEADERS})

# Compiler flags
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Required for filesystem support on older GCC versions
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "9.0")
    target_link_libraries(${PROJECT_NAME} PRIVATE stdc++fs)
endif()

# Installation rules
install(TARGETS ${PROJECT_NAME}
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${HEADERS}
    DESTINATION include/${PROJECT_NAME}
)

# Optional: Build as Node.js addon if node-addon-api is available
find_package(unofficial-node-addon-api CONFIG QUIET)
if(unofficial-node-addon-api_FOUND)
    message(STATUS "Building Node.js addon")
    target_link_libraries(${PROJECT_NAME} PRIVATE unofficial::node-addon-api::node-addon-api)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NAPI_VERSION=8 BUILD_NODE_ADDON)
endif()
