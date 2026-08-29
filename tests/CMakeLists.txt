# =============================================================================
# Test Suite
# =============================================================================
# Test organization:
#   golden/    — SFPE Handbook worked examples (verified to 0.1 s)
#   analytic/  — Mathematical property verification
#   rimea/     — RiMEA 4.0 test cases (European verification standard)
#   imo/       — IMO MSC.1/Circ.1533 adapted problems
#   property/  — Property-based (invariant) tests
#   determinism/— Bit-exact replay verification
# =============================================================================

# Catch2 v3 discovery
include(Catch)

# =============================================================================
# GOLDEN TESTS (SFPE Handbook worked examples — the highest-priority tests)
# =============================================================================
add_executable(golden_tests
    golden/golden_example_1.cpp
    golden/golden_example_2_first.cpp
    golden/golden_example_2_second.cpp
    golden/golden_example_2_variants.cpp
    golden/mustfail_v45_table.cpp
    golden/mustfail_v45_stair_flow.cpp
    golden/mustfail_v43_quartic.cpp
)

target_link_libraries(golden_tests PRIVATE
    evacsim_core
    evacsim_hydraulic
    Catch2::Catch2WithMain
)

target_include_directories(golden_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(golden_tests
    TEST_PREFIX "golden."
    PROPERTIES
        LABELS "golden"
)

# =============================================================================
# ANALYTIC TESTS (mathematical property verification)
# =============================================================================
add_executable(analytic_tests
    analytic/analytic_speed_law.cpp
    analytic/analytic_weidmann.cpp
    analytic/analytic_philox_vectors.cpp
    analytic/analytic_philox_streams.cpp
    analytic/analytic_packing.cpp
    analytic/analytic_contact_stability.cpp
    analytic/analytic_impatience_bounds.cpp
    analytic/analytic_door_rule.cpp
    analytic/analytic_premovement_lognormal.cpp
    analytic/analytic_sleeping_matrix.cpp
)

target_link_libraries(analytic_tests PRIVATE
    evacsim_core
    evacsim_sim
    Catch2::Catch2WithMain
)

target_include_directories(analytic_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(analytic_tests
    TEST_PREFIX "analytic."
    PROPERTIES
        LABELS "analytic"
)

# =============================================================================
# RiMEA TESTS (European verification standard, Phase 3+)
# =============================================================================
add_executable(rimea_tests
    rimea/rimea_01_corridor_speed.cpp
    rimea/rimea_03_corridor_density.cpp
    rimea/rimea_05_narrowing.cpp
    rimea/rimea_06_t_junction.cpp
    rimea/rimea_08_exit_choice.cpp
    rimea/rimea_11_stair_single.cpp
    rimea/rimea_12_stairwell.cpp
    rimea/rimea_13_mixed_abilities.cpp
    rimea/rimea_14_detection_times.cpp
)

target_link_libraries(rimea_tests PRIVATE
    evacsim_core
    evacsim_sim
    evacsim_hydraulic
    Catch2::Catch2WithMain
)

target_include_directories(rimea_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(rimea_tests
    TEST_PREFIX "rimea."
    PROPERTIES
        LABELS "rimea"
)

# =============================================================================
# PROPERTY TESTS (invariant-based)
# =============================================================================
add_executable(property_tests
    property/property_speed_monotonic.cpp
    property/property_weidmann_monotonic.cpp
    property/property_no_nan.cpp
    property/property_agent_conservation.cpp
)

target_link_libraries(property_tests PRIVATE
    evacsim_core
    evacsim_sim
    Catch2::Catch2WithMain
)

target_include_directories(property_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

catch_discover_tests(property_tests
    TEST_PREFIX "property."
    PROPERTIES
        LABELS "property"
)

# =============================================================================
# TEST FIXTURES
# =============================================================================
# The params/ directory is needed by all tests that load parameters.
# We copy it to the build directory so tests can find it.
file(COPY ${CMAKE_SOURCE_DIR}/params
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR})