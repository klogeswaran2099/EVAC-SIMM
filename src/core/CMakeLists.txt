
---

### File 20: `src/core/CMakeLists.txt`

Save as `evacsim/src/core/CMakeLists.txt`:

```cmake
# Core library: RNG, params, config, logging, errors
add_library(evacsim_core STATIC
    src/philox.cpp
    src/params.cpp
    src/config.cpp
    src/logging.cpp
    src/errors.cpp
)

target_include_directories(evacsim_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_BINARY_DIR}/../../generated
)

target_link_libraries(evacsim_core
    PUBLIC
        tomlplusplus::tomlplusplus
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        Threads::Threads
)

# Determinism-critical: ensure no FMA contraction in core math
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(evacsim_core PRIVATE
        -ffp-contract=off
        -fno-fast-math
    )
endif()