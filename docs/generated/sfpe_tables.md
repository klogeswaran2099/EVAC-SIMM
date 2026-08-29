# SFPE Hydraulic Model Tables (GENERATED — DO NOT EDIT)

Generated from: `params/sfpe.toml`
Source: SFPE Handbook 5th Ed., Ch. 59 (Gwynne & Rosenbaum 2016) †

## Constants (Eq. 59.5) †

| Parameter | Value |
|---|---|
| a (space requirement) | 0.266 m²/person |
| Unimpeded density threshold | 0.54 p/m² |
| Jam density | 3.76 p/m² |
| Max-flow density | 1.88 p/m² |

## Design Guidance †

| Parameter | Value |
|---|---|
| Design max density | 1.9 p/m² |
| Crush warning density | 4.0 p/m² |

## Boundary Layer Widths (Table 59.1) †

| Component | BL (in.) | BL (m) | Note |
|---|---|---|---|
| Stairways - wall or side of tread | 6 | 0.15 |  |
| Railings, handrails | 3.5 | 0.09 | Use only if it results in a lesser effective width. Only protrusions > 2.5 in (63.5 mm) need consideration. |
| Theater chairs, stadium benches | 0 | 0.0 |  |
| Corridor, ramp walls | 8 | 0.2 |  |
| Obstacles | 4 | 0.1 |  |
| Wide concourses, passageways | 18 | 0.46 |  |
| Door, archways | 6 | 0.15 |  |

## Component Speed Constants (Tables 59.2, 59.4, 59.5) †

| Component | k (m/s) | S_max (m/s) | Fs,max (p/s/m) |
|---|---|---|---|
| Corridor, aisle, ramp, doorway | 1.4 | 1.19 | 1.3 |
| Stair, 7.5/10 in (190.5/254 mm) | 1.0 | 0.85 | 0.94 |
| Stair, 7/11 in (178/279 mm) | 1.08 | 0.95 | 1.01 |
| Stair, 6.5/12 in (165/305 mm) | 1.16 | 1.0 | 1.09 |
| Stair, 6.5/13 in (165/330 mm) | 1.23 | 1.05 | 1.16 |

## Rise-to-Travel Conversion (Table 59.3) †

| Stair | Factor |
|---|---|
| stair_75_10 | 1.66 |
| stair_70_11 | 1.85 |
| stair_65_12 | 2.08 |
| stair_65_13 | 2.22 |

## Door Mechanism Rule †

Maximum flow per leaf (not held open): **50 p/min** †

## Purser Method Parameters †

| Parameter | Value |
|---|---|
| tp_e99 multiplier range | 4.0–5.0 × mean |
| tp_e1 fallback | mean |
| Distribution | lognormal |
