# Hydraulic library: SFPE network-flow simulation
add_library(evacsim_hydraulic STATIC
    src/network.cpp
    src/queue_sim.cpp
    src/transitions.cpp
    src/purser.cpp
    src/safety_factor.cpp
)

target_include_directories(evacsim_hydraulic
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(evacsim_hydraulic
    PUBLIC
        evacsim_core
        evacsim_building
)