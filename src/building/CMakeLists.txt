# Building library: geometry, nav graph, JSON schema, reachability
add_library(evacsim_building STATIC
    src/building.cpp
    src/geometry.cpp
    src/navgraph.cpp
    src/reachability.cpp
    src/schema.cpp
)

target_include_directories(evacsim_building
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(evacsim_building
    PUBLIC
        evacsim_core
        nlohmann_json::nlohmann_json
)