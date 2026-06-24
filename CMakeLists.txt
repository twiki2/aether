cmake_minimum_required(VERSION 3.20)
project(aether VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(AETHER_BUILD_TESTS "Build unit tests" ON)
option(AETHER_BUILD_TOOLS "Build utility tools" ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBURING REQUIRED liburing IMPORTED_TARGET)

file(GLOB_RECURSE AETHER_LIB_SOURCES "src/aether/*.cpp")
list(REMOVE_ITEM AETHER_LIB_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

add_library(aether STATIC ${AETHER_LIB_SOURCES})
target_include_directories(aether
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(aether PUBLIC PkgConfig::LIBURING)
target_compile_definitions(aether PRIVATE AETHER_VERSION="${PROJECT_VERSION}")

add_executable(aether-bench src/main.cpp)
target_link_libraries(aether-bench PRIVATE aether)

if(AETHER_BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_subdirectory(tests)
endif()

if(AETHER_BUILD_TOOLS)
    add_subdirectory(tools)
endif()
