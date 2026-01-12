cmake_minimum_required(VERSION 3.16)
project(retroWAP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(BUILD_TESTING "Build tests" ON)

find_package(Qt6 COMPONENTS Widgets Network Test QUIET)
if(Qt6_FOUND)
  set(QT_VERSION_MAJOR 6)
  set(QT_LIBS Qt6::Widgets Qt6::Network)
  set(QT_TEST_LIB Qt6::Test)
else()
  find_package(Qt5 REQUIRED COMPONENTS Widgets Network Test)
  set(QT_VERSION_MAJOR 5)
  set(QT_LIBS Qt5::Widgets Qt5::Network)
  set(QT_TEST_LIB Qt5::Test)
endif()

add_subdirectory(core)
add_subdirectory(app)

if(BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()
