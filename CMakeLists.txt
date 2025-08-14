cmake_minimum_required(VERSION 3.10)
project(libiotbatch VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add include directory
include_directories(include)

# Create the library target
add_library(libiotbatch
    src/flush_policy.cpp
    src/thread_loop.cpp
    src/metrics.cpp
)

# Set target properties
target_include_directories(libiotbatch PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(libiotbatch PUBLIC cxx_std_17)

# Link threading library
find_package(Threads REQUIRED)
target_link_libraries(libiotbatch PUBLIC Threads::Threads)

# Enable testing
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    
    # Find Catch2
    find_package(Catch2 3 QUIET)
    if(NOT Catch2_FOUND)
        # Fallback: include Catch2 single header
        message(STATUS "Catch2 not found, downloading single header...")
        file(DOWNLOAD 
            "https://github.com/catchorg/Catch2/releases/download/v3.4.0/catch_amalgamated.hpp"
            "${CMAKE_CURRENT_BINARY_DIR}/catch_amalgamated.hpp"
        )
        file(DOWNLOAD 
            "https://github.com/catchorg/Catch2/releases/download/v3.4.0/catch_amalgamated.cpp"
            "${CMAKE_CURRENT_BINARY_DIR}/catch_amalgamated.cpp"
        )
        
        add_library(Catch2 ${CMAKE_CURRENT_BINARY_DIR}/catch_amalgamated.cpp)
        target_include_directories(Catch2 PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
        add_library(Catch2::Catch2WithMain ALIAS Catch2)
    endif()
    
    # Test executable
    add_executable(test_libiotbatch
        tests/test_batcher.cpp
        tests/test_flush_policy.cpp
        tests/test_thread_loop.cpp
    )
    
    target_link_libraries(test_libiotbatch 
        PRIVATE 
        libiotbatch 
        Catch2::Catch2WithMain
    )
    
    # Register test
    add_test(NAME libiotbatch_tests COMMAND test_libiotbatch)
endif()

# Install configuration
install(TARGETS libiotbatch
    EXPORT libiotbatchTargets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    INCLUDES DESTINATION include
)

# Build examples
option(BUILD_EXAMPLES "Build examples" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

install(DIRECTORY include/libiotbatch
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp"
)

install(EXPORT libiotbatchTargets
    FILE libiotbatchTargets.cmake
    NAMESPACE libiotbatch::
    DESTINATION lib/cmake/libiotbatch
)

# Create package config
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    libiotbatchConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/libiotbatchConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/libiotbatchConfig.cmake"
    INSTALL_DESTINATION lib/cmake/libiotbatch
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/libiotbatchConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/libiotbatchConfigVersion.cmake"
    DESTINATION lib/cmake/libiotbatch
)
