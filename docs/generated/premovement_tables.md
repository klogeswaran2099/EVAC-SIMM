# Pre-Evacuation Tables (GENERATED — DO NOT EDIT)

Generated from: `params/premovement.toml`

## Occupancy Distributions ‡

Lognormal (median, σ_ln) by alarm quality

| Occupancy | Alarm Quality | Median (s) | σ_ln | 99th Pct (s) |
|---|---|---|---|---|
| Business / Office | functioning | 90 | 0.5 | 288 |
| Business / Office | degraded | 200 | 0.7 | 1019 |
| Business / Office | absent | 900 | 0.9 | 7301 |
| Residential (Awake Occupants) | functioning | 200 | 0.7 | 1019 |
| Residential (Awake Occupants) | degraded | 450 | 0.8 | 2893 |
| Residential (Awake Occupants) | absent | 3000 | 1.2 | 48902 |
| Mercantile / Retail | functioning | 35 | 0.5 | 112 |
| Industrial | functioning | 97 | 0.5 | 310 |
| Educational — Adult / Library | functioning | 80 | 0.6 | 323 |
| Educational — Adult / Library | degraded | 194 | 0.6 | 783 |
| Educational — Children (Phased Evacuation) | functioning | 25 | 0.4 | 63 |
| Health Care (Ambulatory Patients) | functioning | 50 | 0.5 | 160 |
| Assembly (Cinema, Theatre, Restaurant) | functioning | 30 | 0.5 | 96 |
| Transport (Underground Stations) | functioning | 300 | 0.9 | 2434 |

## Cue Factors ‡

Applied multiplicatively to the base distribution's median.

| Factor | Multiplier | Range |
|---|---|---|
| Live directive voice (five-W content) | 0.3 | [0.2, 0.6] |
| Pre-recorded alert-only voice (no directive content) | 0.5 | [0.4, 0.7] |
| Trained staff directing evacuation | 0.25 | [0.2, 0.35] |
| Population trained in evacuation procedures | 0.6 | [0.5, 0.7] |
| First-stage (standby) alert in a two-stage system | 3.5 | [3.0, 4.0] |
| History of false alarms in the building | 1.5 | [1.0, 3.0] |
