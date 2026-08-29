cmake_minimum_required(VERSION 3.24)
project(evacsim
    VERSION 1.1.0
    DESCRIPTION "Building evacuation simulator with SFPE hydraulic and agent-based steering modes"
    LANGUAGES CXX
)

# =============================================================================
# COMPILER SETTINGS — determinism-critical
# =============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Determinism flags: no FMA contraction, no fast-math
# These MUST be set before any targets are defined
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -ffp-contract=off
        -fno-fast-math
    )
    # -ffp-contract=off: prevents FMA contraction that differs across
    #   microarchitectures (determinism across CPU generations)
    # -fno-fast-math: disables aggressive FP optimizations that violate
    #   IEEE 754 (determinism + correctness)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    add_compile_options(
        /fp:precise
        # /fp:precise: MSVC's determinism-safe FP mode (no /fp:fast)
    )
endif()

# =============================================================================
# OPTIONS
# =============================================================================
option(EVACSIM_BUILD_TESTS     "Build test suite" ON)
option(EVACSIM_BUILD_VIEWER    "Build Three.js viewer (requires Node.js)" OFF)
option(EVACSIM_ENABLE_CUDA     "Enable CUDA backend (Phase 7)" OFF)
option(EVACSIM_WERROR          "Treat warnings as errors" OFF)
option(EVACSIM_ENABLE_LTO      "Enable link-time optimization (Release only)" OFF)

if(EVACSIM_WERROR)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        add_compile_options(/W4 /WX)
    endif()
else()
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -Wpedantic)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        add_compile_options(/W4)
    endif()
endif()

# =============================================================================
# VERSION CONFIGURATION (written to config header)
# =============================================================================
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/version.hpp
    @ONLY
)

# =============================================================================
# DEPENDENCIES (fetched via FetchContent — no system installs required)
# =============================================================================
include(FetchContent)

# --- toml++ (TOML parser, header-only) ---
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus
    GIT_TAG        v3.4.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(tomlplusplus)

# --- spdlog (logging) ---
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog
    GIT_TAG        v1.14.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(spdlog)

# --- Catch2 v3 (testing) ---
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

# --- nlohmann_json (JSON parsing for building schema) ---
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# =============================================================================
# CUDA (Phase 7 — not active in Phase 1)
# =============================================================================
if(EVACSIM_ENABLE_CUDA)
    enable_language(CUDA)
    set(CMAKE_CUDA_STANDARD 17)
    set(CMAKE_CUDA_STANDARD_REQUIRED ON)
    # CUDA architecture targets: RTX 3060 Ti = SM 86, RTX 4070 = SM 89
    set(CMAKE_CUDA_ARCHITECTURES 86;89)
    add_subdirectory(src/gpu)
endif()

# =============================================================================
# LIBRARY TARGETS
# =============================================================================
add_subdirectory(src/core)
add_subdirectory(src/building)
add_subdirectory(src/hydraulic)
add_subdirectory(src/sim)

# =============================================================================
# EXECUTABLE TARGETS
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
# TEST SUITE
# =============================================================================
if(EVACSIM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =============================================================================
# INSTALL
# =============================================================================
include(GNUInstallDirs)
install(TARGETS evacsim RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY params/ DESTINATION ${CMAKE_INSTALL_DATADIR}/evacsim/params)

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
message(STATUS "  FP determinism:   -ffp-contract=off -fno-fast-math (or /fp:precise)")
message(STATUS "  RNG:              Philox4x32-10 (from day 1)")
message(STATUS "")