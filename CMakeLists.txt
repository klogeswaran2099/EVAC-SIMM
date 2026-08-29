cmake_minimum_required(VERSION 3.24)
project(evacsim
    VERSION 1.1.0
    DESCRIPTION "Building evacuation simulator with SFPE hydraulic and agent-based steering modes"
    LANGUAGES CXX
)

# =============================================================================
# COMPILER SETTINGS
# =============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Determinism flags: no FMA contraction, no fast-math
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-ffp-contract=off -fno-fast-math)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    add_compile_options(/fp:precise)
endif()

# =============================================================================
# OPTIONS
# =============================================================================
option(EVACSIM_BUILD_TESTS     "Build test suite" ON)
option(EVACSIM_BUILD_VIEWER    "Build Three.js viewer" OFF)
option(EVACSIM_ENABLE_CUDA     "Enable CUDA backend" OFF)
option(EVACSIM_WERROR          "Treat warnings as errors" OFF)

if(EVACSIM_WERROR)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        add_compile_options(/W4 /WX)
    endif()
endif()

# =============================================================================
# THREADS (must be before subdirectories)
# =============================================================================
find_package(Threads REQUIRED)

# Windows: Threads might not create an imported target if not needed
if(NOT TARGET Threads::Threads)
    add_library(Threads::Threads INTERFACE IMPORTED)
endif()

# =============================================================================
# VERSION CONFIGURATION
# =============================================================================
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/version.hpp
    @ONLY
)

# =============================================================================
# DEPENDENCIES
# =============================================================================
include(FetchContent)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus
    GIT_TAG        v3.4.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(tomlplusplus)

FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog
    GIT_TAG        v1.14.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(spdlog)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

if(EVACSIM_BUILD_TESTS)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2
        GIT_TAG        v3.5.2
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

# =============================================================================
# LIBRARY TARGETS
# =============================================================================
add_subdirectory(src/core)
add_subdirectory(src/building)
add_subdirectory(src/hydraulic)
add_subdirectory(src/sim)

# =============================================================================
# EXECUTABLE
# =============================================================================
add_executable(evacsim
    src/tools/cli.cpp
)

target_link_libraries(evacsim PRIVATE
    evacsim_core
    evacsim_building
    evacsim_hydraulic
    evacsim_sim
    spdlog::spdlog
)

target_include_directories(evacsim PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/generated
)

# =============================================================================
# TESTS
# =============================================================================
if(EVACSIM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =============================================================================
# SUMMARY
# =============================================================================
message(STATUS "")
message(STATUS "EVAC-SIM ${PROJECT_VERSION} configuration summary:")
message(STATUS "  Build type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "  Compiler:         ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  C++ standard:     ${CMAKE_CXX_STANDARD}")
message(STATUS "  Tests:            ${EVACSIM_BUILD_TESTS}")
message(STATUS "  Warnings as err:  ${EVACSIM_WERROR}")
message(STATUS "  CUDA:             ${EVACSIM_ENABLE_CUDA}")
message(STATUS "  Viewer:           ${EVACSIM_BUILD_VIEWER}")
message(STATUS "")
message(STATUS "  FP determinism:   enforced")
message(STATUS "  RNG:              Philox4x32-10")
message(STATUS "")