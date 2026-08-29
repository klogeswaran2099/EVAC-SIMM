EVAC-SIM

Building evacuation simulator supporting performance-based life-safety analysis.
Two Engines

    Hydraulic Mode — SFPE network-flow implementation for code-compliancescreening and bottleneck identification. Millisecond solve times.
    Steering Mode — Agent-based microscopic simulation (ORCA + contactforces) for realistic RSET estimation and design iteration.

Design Principles

    Err conservative. Contested values choose the longer-RSET side.
    One source of truth per number. All parameters in versioned TOMLfiles; spec tables are generated, never hand-edited.
    Determinism is architectural. Philox counter-based RNG, previous-framereads, canonical ordering — from the first line of code.
    Validation gates every phase. RiMEA + IMO + analytic + golden vectors.
    Informed compromises, defended. Every limitation is documented withits source and reason.

Parameter Provenance

Every numeric parameter carries a provenance tag:

    [P1] — Quoted from a primary source physically in hand
    [P2] — Consistent with ≥2 secondary sources, pending primary verification
    [P3] — Engineering judgment, flagged, barred from compliance-labeled output

The SFPE Handbook 5th Edition (Chapters 56-60, 64) has been fully extractedand verified. See docs/generated/provenance_report.md for the live census.
Quick Start

# Clone and configuregit clone <repository>cd evacsimcmake --preset default# Buildcmake --build --preset default# Run tests (once implemented)ctest --preset all# Generate parameter tablespython tools/gentables.py

Repository Structure
text
 
  
 
 
params/          Parameter files (TOML, provenance-tagged)
src/core/        Philox RNG, config, logging, errors
src/building/    Building model, geometry, nav graph
src/hydraulic/   SFPE network-flow mode
src/sim/         Agent-based steering mode
tests/           Test suites (golden, analytic, RiMEA, IMO, property)
tools/           gentables, provenance linter, param validator
docs/            Generated tables, spec, source archives
 
 
Determinism

CPU runs are bit-exact reproducible (same binary + platform + config +
seed → identical output hash). GPU runs (Phase 7+) are statistically
verified against the CPU reference.

The determinism replay test runs in CI on every merge.
License

TBD (pending user decision)