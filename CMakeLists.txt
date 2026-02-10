
cmake_minimum_required(VERSION 3.6)

enable_testing()

FIND_PACKAGE(GTest REQUIRED)
FIND_PACKAGE(FFTW3 REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

project(simple_detector)
add_library(simple_detector include/detector/detector.h src/detecotor.cpp)
target_link_libraries(simple_detector PUBLIC logger)

target_include_directories(simple_detector PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/
)

add_executable(simple_detector_test test/test.cpp)
target_link_libraries(simple_detector PUBLIC fftw3)
target_link_libraries(simple_detector_test PUBLIC simple_detector)
target_link_libraries(simple_detector_test PRIVATE
        GTest::gtest GTest::gmock GTest::gtest_main )

add_test(NAME simple_detector COMMAND simple_detector_test)
