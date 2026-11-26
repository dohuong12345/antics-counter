cmake_minimum_required(VERSION 3.21)

project(antics-counter VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK is not set. Install Geode SDK v6.0.0 and set GEODE_SDK to its directory.")
endif()

if (NOT WIN32)
    message(FATAL_ERROR "This project currently targets Windows x64 only.")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# GDR2 parser used for modern .gdr2 macro files.
# CPM is provided by the Geode SDK CMake setup.
CPMAddPackage("gh:maxnut/GDReplayFormat#gdr2")

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(${PROJECT_NAME} SHARED ${SOURCES})
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_link_libraries(${PROJECT_NAME} PRIVATE libGDR)

setup_geode_mod(${PROJECT_NAME})
