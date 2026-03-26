cmake_minimum_required(VERSION 3.10)
project(DiagnosticsSystem VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compilation options
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Main library
add_library(diagnostics STATIC 
    diagnostics.cpp 
    diagnostics.h
)

# Main programme
add_executable(diagnostics_program main.cpp)
target_link_libraries(diagnostics_program diagnostics)

# Comprehensive tests
add_executable(comprehensive_tests comprehensive_tests.cpp)
target_link_libraries(comprehensive_tests diagnostics)

# Legacy tests (if Google Test is available)
find_package(GTest QUIET)
if(GTest_FOUND)
    enable_testing()
    
    include_directories(${GTEST_INCLUDE_DIRS})
    
    add_executable(test_fur test_fur.cpp)
    target_link_libraries(test_fur diagnostics ${GTEST_LIBRARIES} pthread)
    
    add_executable(test_obrfur test_obrfur.cpp)
    target_link_libraries(test_obrfur diagnostics ${GTEST_LIBRARIES} pthread)
    
    add_executable(test_inform test_inform.cpp)
    target_link_libraries(test_inform diagnostics ${GTEST_LIBRARIES} pthread)
    
    add_test(NAME FurTest COMMAND test_fur)
    add_test(NAME ObrFurTest COMMAND test_obrfur)
    add_test(NAME InformTest COMMAND test_inform)
    
    message(STATUS "Google Test found – tests enabled")
else()
    message(STATUS "Google Test not found – old tests have been disabled")
endif()

# Installation
install(TARGETS diagnostics_program comprehensive_tests
        RUNTIME DESTINATION bin)

# Build information
message(STATUS "")
message(STATUS "════════════════════════════════════════")
message(STATUS "  DiagnosticsSystem project configuration")
message(STATUS "════════════════════════════════════════")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "════════════════════════════════════════")
message(STATUS "")
message(STATUS "Available targets:")
message(STATUS "  diagnostics_program      - Main programme")
message(STATUS "  comprehensive_tests      - Comprehensive tests")
if(GTest_FOUND)
message(STATUS "  test_fur                 - Testing the fur() function")
message(STATUS "  test_obrfur              - Test of the obrfur() function")
message(STATUS "  test_inform              - Testing the inform() function")
endif()
message(STATUS "")
