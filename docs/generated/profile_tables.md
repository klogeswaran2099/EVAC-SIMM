# Occupant Profile Tables (GENERATED — DO NOT EDIT)

Generated from: `params/profiles.toml`

## Profile Geometry ‡

| Profile | Radius (m) | Footprint | Mass (kg) | Egress Class | Stairs? |
|---|---|---|---|---|---|
| Adult Male | 0.225–0.25 | circle | 80 | standard | Yes |
| Adult Female | 0.2–0.225 | circle | 65 | standard | Yes |
| Elderly (65+) | 0.2–0.225 | circle | 70 | standard | Yes |
| Child 6-12 | 0.15–0.175 | circle | 35 | standard | Yes |
| Child <6 | 0.125–0.15 | circle | 20 | tethered | **No** |
| Cane / Walking Stick | 0.2–0.225 | circle | 75 | impaired | Yes |
| Crutch User | 0.2–0.225 | circle | 75 | impaired | Yes |
| Rollator / Frame | 0.25–0.3 | circle | 75 | refuge | **No** |
| Blind / Visually Impaired | 0.2–0.225 | circle | 75 | impaired | Yes |
| Wheelchair (Manual) | 0.325 | rect | 90 | refuge | **No** |
| Wheelchair (Electric) | 0.325 | rect | 110 | refuge | **No** |

## Speed Distributions ‡

Truncated normal (μ ± σ, [lo, hi]) — sampled per agent.

| Profile | Component | μ (m/s) | σ | Truncation |
|---|---|---|---|---|
| adult_male | level | 1.35 | 0.15 | [0.9, 1.8] |
| adult_female | level | 1.25 | 0.15 | [0.8, 1.7] |
| elderly | level | 1.0 | 0.2 | [0.55, 1.35] |
| child_6_12 | level | 0.95 | 0.15 | [0.6, 1.3] |
| child_under_6 | level | 0.7 | 0.15 | [0.4, 1.0] |
| cane | level | 0.81 | 0.35 | [0.26, 1.6] |
| crutches | level | 0.9 | 0.3 | [0.37, 1.35] |
| rollator | level | 0.57 | 0.29 | [0.1, 1.02] |
| blind | level | 0.98 | 0.2 | [0.35, 1.72] |
| wheelchair_manual | level | 0.7 | 0.3 | [0.3, 1.3] |
| wheelchair_electric | level | 1.0 | 0.4 | [0.6, 1.6] |
| adult_male | stair_down | 0.75 | 0.12 | [0.45, 1.05] |
| adult_female | stair_down | 0.7 | 0.12 | [0.4, 1.0] |
| elderly | stair_down | 0.5 | 0.18 | [0.18, 0.85] |
| child_6_12 | stair_down | 0.65 | 0.2 | [0.3, 1.1] |
| cane | stair_down | 0.32 | 0.12 | [0.11, 0.49] |
| crutches | stair_down | 0.3 | 0.15 | [0.12, 0.68] |
| blind | stair_down | 0.73 | 0.1 | [0.54, 0.92] |
| adult_male | stair_up | 0.6 | 0.1 | [0.35, 0.85] |
| adult_female | stair_up | 0.55 | 0.1 | [0.3, 0.8] |
| elderly | stair_up | 0.35 | 0.1 | [0.13, 0.62] |
| child_6_12 | stair_up | 0.5 | 0.12 | [0.25, 0.8] |
| cane | stair_up | 0.35 | 0.11 | [0.18, 0.49] |
| blind | stair_up | 0.6 | 0.1 | [0.4, 0.85] |
| elderly | ramp | 0.51 | 0.2 | [0.18, 1.04] |
| cane | ramp | 0.52 | 0.2 | [0.21, 1.05] |
| crutches | ramp | 0.46 | 0.1 | [0.35, 0.53] |
| rollator | ramp | 0.35 | 0.15 | [0.1, 0.52] |
| wheelchair_manual | ramp_self | 0.6 | 0.3 | [0.0, 1.9] |
| wheelchair_manual | ramp_assisted | 0.89 | 0.2 | [0.53, 1.05] |
| wheelchair_electric | ramp | 1.25 | 0.4 | [0.4, 2.4] |

## Door Traversal Delays ‡

| Profile | Mean (s) | Range (s) |
|---|---|---|
| standard | 1.0 | [0.5, 1.5] |
| cane | 4.0 | [1.4, 9.7] |
| crutches | 3.5 | [2.2, 6.3] |
| rollator | 6.5 | [1.7, 17.0] |
| wheelchair | 5.0 | [2.0, 8.0] |

## Assisted Movement Speeds ‡

| Device | Component | μ (m/s) |
|---|---|---|
| evacuation_chair | level | 1.46 |
| carry_chair | level | 1.5 |
| stretcher | level | 1.04 |
| drag_mattress | level | 0.89 |
| assisted_wheelchair | level | 1.3 |
| evacuation_chair | stair_down | 0.83 |
| evacuation_chair_untrained | stair_down | 0.5 |
| evacuation_chair_real | stair_down | 0.21 |
| extended_handle_chair | stair_down | 0.75 |
| friction_track | stair_down | 0.83 |
| basic_stair_chair | stair_down | 0.34 |
| manual_wheelchair_carry | stair_down | 0.37 |
| carry_chair | stair_down | 0.58 |
| stretcher | stair_down | 0.53 |
| assisted_by_occupant | stair_down | 0.25 |
| assisted_by_firefighter | stair_down | 0.18 |

## Packing Limits (validation constraint)

Formula: 1 / (2 * sqrt(3) * r^2)

| Radius (m) | Max Density (p/m²) |
|---|---|
| 0.25 | 4.62 |
| 0.24 | 5.01 |
| 0.225 | 5.69 |
| 0.325 | 2.72 |
