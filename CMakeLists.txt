cmake_minimum_required(VERSION 3.10)
project(cflag LANGUAGES CXX)

set(CFLAG_IS_TOP_LEVEL OFF)
if (CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CFLAG_IS_TOP_LEVEL ON)
endif()

if (CFLAG_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(CFLAG_BUILD_EXAMPLE "Build the cflag example" ${CFLAG_IS_TOP_LEVEL})
option(CFLAG_BUILD_TESTS "Build the cflag test suite" OFF)
option(CFLAG_ENABLE_COVERAGE "Enable GCC/Clang coverage instrumentation" OFF)
option(CFLAG_BUILD_MODULE "Build the cflag C++20 named module (cflag::module)" OFF)

add_library(cflag INTERFACE)
add_library(cflag::cflag ALIAS cflag)
target_include_directories(cflag INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:include>"
)
target_compile_features(cflag INTERFACE cxx_std_11)

if (CFLAG_ENABLE_COVERAGE)
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(cflag INTERFACE --coverage -fno-omit-frame-pointer)
        target_link_libraries(cflag INTERFACE --coverage)
    else()
        message(FATAL_ERROR "Coverage is only supported with GCC or Clang")
    endif()
endif()

if (CFLAG_BUILD_MODULE)
    if (CMAKE_VERSION VERSION_LESS 3.28)
        message(FATAL_ERROR "CFLAG_BUILD_MODULE requires CMake 3.28 or newer")
    endif()
    if (NOT CMAKE_GENERATOR MATCHES "Ninja|Visual Studio")
        message(FATAL_ERROR "CFLAG_BUILD_MODULE requires the Ninja or Visual Studio generator")
    endif()
    # Scan C++20 sources for imports so in-tree consumers (example, tests) find
    # the module despite the project's older cmake_minimum_required.
    cmake_policy(SET CMP0155 NEW)

    add_library(cflag_module STATIC)
    add_library(cflag::module ALIAS cflag_module)
    target_sources(cflag_module PUBLIC
        FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/modules"
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/modules/cflag.cppm"
    )
    target_link_libraries(cflag_module PUBLIC cflag::cflag)
    target_compile_features(cflag_module PUBLIC cxx_std_20)
    set_target_properties(cflag_module PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
endif()

if (CFLAG_BUILD_EXAMPLE)
    set(CFLAG_EXAMPLES example flag_file_json flag_file_yaml flag_file_gflags)
    foreach(name IN LISTS CFLAG_EXAMPLES)
        add_executable(${name} example/${name}.cc)
        target_link_libraries(${name} PRIVATE cflag::cflag)
        target_compile_definitions(${name} PRIVATE
            CFLAG_EXAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/example"
        )
        set_target_properties(${name} PROPERTIES
            CXX_EXTENSIONS OFF
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
        )
    endforeach()

    if (CFLAG_BUILD_MODULE)
        add_executable(example_module example/example_module.cc)
        target_link_libraries(example_module PRIVATE cflag::module)
        set_target_properties(example_module PROPERTIES
            CXX_EXTENSIONS OFF
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
        )
    endif()
endif()

if (CFLAG_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
