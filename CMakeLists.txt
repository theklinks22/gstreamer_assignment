cmake_minimum_required(VERSION 3.16)
project(gstreamer_take_home_project)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Suppress GLib/GStreamer deprecation warnings for older Ubuntu versions
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wno-deprecated-declarations)
endif()

# Coverage option
option(ENABLE_COVERAGE "Enable code coverage" OFF)

# Coverage flags
if(ENABLE_COVERAGE)
    message(STATUS "Code coverage enabled")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage -fprofile-arcs -ftest-coverage")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} --coverage -fprofile-arcs -ftest-coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} --coverage")
endif()

# Find GStreamer
find_package(PkgConfig REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0)
pkg_check_modules(GSTREAMER_RTSP_SERVER REQUIRED gstreamer-rtsp-server-1.0)

# Find Boost (required for Crow)
find_package(Boost REQUIRED COMPONENTS system thread)

# Add external libraries include directory
include_directories(${CMAKE_SOURCE_DIR}/external)

# Enable testing at the project root level
enable_testing()

# GoogleTest compatibility layer for different CMake versions
include(FetchContent)

if(CMAKE_VERSION VERSION_LESS "3.20")
    # For CMake 3.16-3.19: Use GoogleTest 1.10.0 with simple target names
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG release-1.10.0
    )
    set(GTEST_MAIN_TARGET "gtest_main")
    set(GMOCK_TARGET "gmock")
elseif(CMAKE_VERSION VERSION_LESS "3.24")
    # For CMake 3.20-3.23: Use GoogleTest 1.12.1 with namespaced targets
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG release-1.12.1
    )
    set(GTEST_MAIN_TARGET "GTest::gtest_main")
    set(GMOCK_TARGET "GTest::gmock")
else()
    # For CMake 3.24+: Use GoogleTest 1.14.0 with modern features
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG v1.14.0
    )
    set(GTEST_MAIN_TARGET "GTest::gtest_main")
    set(GMOCK_TARGET "GTest::gmock")
endif()

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Export target names for use in subdirectories
set(GTEST_MAIN_TARGET ${GTEST_MAIN_TARGET} CACHE STRING "GoogleTest main target name")
set(GMOCK_TARGET ${GMOCK_TARGET} CACHE STRING "GoogleMock target name")

add_subdirectory(common)
add_subdirectory(CameraService)
add_subdirectory(EndpointService)

# Coverage target (only if coverage is enabled)
if(ENABLE_COVERAGE)
    # Find gcov and lcov
    find_program(GCOV_PATH gcov)
    find_program(LCOV_PATH lcov)
    find_program(GENHTML_PATH genhtml)
    
    if(NOT GCOV_PATH)
        message(FATAL_ERROR "gcov not found! Please install gcov.")
    endif()
    
    if(LCOV_PATH AND GENHTML_PATH)
        # Check lcov version to determine supported ignore-errors options
        execute_process(
            COMMAND ${LCOV_PATH} --version
            OUTPUT_VARIABLE LCOV_VERSION_OUTPUT
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        
        # Extract version number (format: "lcov: LCOV version 1.x.x")
        string(REGEX MATCH "([0-9]+)\\.([0-9]+)" LCOV_VERSION_MATCH ${LCOV_VERSION_OUTPUT})
        set(LCOV_MAJOR ${CMAKE_MATCH_1})
        set(LCOV_MINOR ${CMAKE_MATCH_2})
        
        # Set ignore-errors options based on lcov version
        # lcov 1.15+ supports 'mismatch' option, older versions don't
        if(LCOV_MAJOR GREATER 1 OR (LCOV_MAJOR EQUAL 1 AND LCOV_MINOR GREATER_EQUAL 15))
            set(LCOV_IGNORE_ERRORS "gcov,source,graph,mismatch")
            message(STATUS "Using lcov ${LCOV_MAJOR}.${LCOV_MINOR} with mismatch support")
        else()
            set(LCOV_IGNORE_ERRORS "gcov,source,graph")
            message(STATUS "Using lcov ${LCOV_MAJOR}.${LCOV_MINOR} without mismatch support")
        endif()
        
        # Add comprehensive coverage target for all services
        add_custom_target(coverage
            COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}/coverage
            COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/coverage
            
            # Initialize coverage data
            COMMAND ${LCOV_PATH} --directory ${CMAKE_BINARY_DIR} --zerocounters
            
            # Run all tests (continue even if some tests fail)
            COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure || true
            
            # Capture coverage info with error handling
            COMMAND ${LCOV_PATH} --directory ${CMAKE_BINARY_DIR} --capture --output-file ${CMAKE_BINARY_DIR}/coverage/coverage.info
                --rc geninfo_unexecuted_blocks=1
                --ignore-errors ${LCOV_IGNORE_ERRORS}
            
            # Filter out system headers, external libraries, and test directories
            COMMAND ${LCOV_PATH} --remove ${CMAKE_BINARY_DIR}/coverage/coverage.info 
                "/usr/include/*" "*/googletest/*" "*/googlemock/*" "*/tests/*" "*/external/*"
                --output-file ${CMAKE_BINARY_DIR}/coverage/coverage-filtered.info
                --ignore-errors source,unused
            
            # Generate HTML report from filtered coverage data
            COMMAND ${GENHTML_PATH} ${CMAKE_BINARY_DIR}/coverage/coverage-filtered.info 
                --output-directory ${CMAKE_BINARY_DIR}/coverage/html
                --ignore-errors source
            
            COMMENT "Generating comprehensive coverage report for all services..."
            VERBATIM
        )
        
        message(STATUS "Coverage target added. Use 'make coverage' to generate reports.")
    else()
        message(WARNING "lcov and/or genhtml not found. Coverage reports will not be available.")
    endif()
endif()