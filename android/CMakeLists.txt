cmake_minimum_required(VERSION 3.24)
project(chesspp C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(REPO ${CMAKE_CURRENT_SOURCE_DIR}/..)

include(FetchContent)
set(SFML_BUILD_EXAMPLES OFF)
set(SFML_BUILD_TEST_SUITE OFF)
set(SFML_BUILD_DOC OFF)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG ${SFML_VERSION}
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(SFML)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    ${REPO}/src/Chess/*.cpp
    ${REPO}/src/GUI/Shared/*.cpp
    ${REPO}/src/GUI/Android/*.cpp)

add_library(chesspp SHARED ${SOURCES})
target_include_directories(chesspp PRIVATE ${REPO}/include ${REPO}/include/Chess)
target_compile_options(chesspp PRIVATE -fno-exceptions -ffp-contract=off -fexperimental-library)
target_link_options(chesspp PRIVATE -fexperimental-library -Wl,-z,max-page-size=16384)

target_link_libraries(chesspp PRIVATE SFML::Graphics SFML::Audio SFML::Network android log)
target_link_libraries(chesspp PRIVATE -Wl,--whole-archive SFML::Main -Wl,--no-whole-archive)
