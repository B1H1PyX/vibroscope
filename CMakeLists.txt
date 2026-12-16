cmake_minimum_required(VERSION 3.20)
project(vibroscope VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(VIBROSCOPE_WARNINGS_AS_ERRORS "Fail the build on warnings" OFF)

add_library(project_warnings INTERFACE)
if(MSVC)
  target_compile_options(project_warnings INTERFACE /W4 /permissive- /utf-8
    $<$<BOOL:${VIBROSCOPE_WARNINGS_AS_ERRORS}>:/WX>)
else()
  target_compile_options(project_warnings INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    $<$<BOOL:${VIBROSCOPE_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

add_library(vibroscope_core src/gearbox.cpp src/information.cpp src/monitor.cpp src/oscillator.cpp
                            src/spectrum.cpp)
target_include_directories(vibroscope_core PUBLIC include)
target_link_libraries(vibroscope_core PRIVATE project_warnings)

add_executable(vibroscope cli/main.cpp)
target_link_libraries(vibroscope PRIVATE vibroscope_core project_warnings)

include(CTest)
if(BUILD_TESTING)
  include(FetchContent)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz)
  FetchContent_MakeAvailable(googletest)
  add_executable(vibroscope_tests tests/information_test.cpp tests/monitor_test.cpp
                                  tests/oscillator_test.cpp tests/spectrum_test.cpp)
  target_link_libraries(vibroscope_tests PRIVATE vibroscope_core project_warnings GTest::gtest_main)
  include(GoogleTest)
  gtest_discover_tests(vibroscope_tests)
  add_test(NAME cli_oscillator COMMAND vibroscope oscillator 2 0.5 20)
  add_test(NAME cli_rejects_bad_input COMMAND vibroscope oscillator 2 abc 20)
  set_tests_properties(cli_rejects_bad_input PROPERTIES WILL_FAIL ON)
endif()
