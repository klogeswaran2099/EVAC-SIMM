# Simulation library: agent-based steering mode
add_library(evacsim_sim STATIC
    src/agent.cpp
    src/spatial_hash.cpp
    src/flow_field.cpp
    src/orca.cpp
    src/contact.cpp
    src/behavior.cpp
    src/stairs.cpp
    src/integration.cpp
)

target_include_directories(evacsim_sim
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(evacsim_sim
    PUBLIC
        evacsim_core
        evacsim_building
        Threads::Threads
)

# GPU-compatible SoA layout is enforced by convention (no pointer-chasing
# in hot loops); see spec §4.3 for the full compatibility contract.