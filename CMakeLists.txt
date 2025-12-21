cmake_minimum_required(VERSION 3.10)
project(DiagnosticsTests)

set(CMAKE_CXX_STANDARD 17)

enable_testing()

# Підключення Google Test
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

add_library(diagnostics STATIC diagnostics.cpp diagnostics.h)

add_executable(test_fur test_fur.cpp)
target_link_libraries(test_fur diagnostics ${GTEST_LIBRARIES} pthread)

add_executable(test_obrfur test_obrfur.cpp)
target_link_libraries(test_obrfur diagnostics ${GTEST_LIBRARIES} pthread)

add_executable(test_inform test_inform.cpp)
target_link_libraries(test_inform diagnostics ${GTEST_LIBRARIES} pthread)

add_test(NAME FurTest COMMAND test_fur)
add_test(NAME ObrFurTest COMMAND test_obrfur)
add_test(NAME InformTest COMMAND test_inform)
