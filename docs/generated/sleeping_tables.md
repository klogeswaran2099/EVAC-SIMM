# Sleeping Arousal Tables (GENERATED — DO NOT EDIT)

Generated from: `params/sleeping.toml`

## Signal Classes

| ID | Label |
|---|---|
| tone_high | High-frequency tone alarm (3100-4000 Hz) |
| tone_low | Low-frequency T-3 alarm (500-2500 Hz) |
| voice_basic | Generic voice (actor/recorded, non-personalized) |
| voice_parent | Parent's voice (personalized, includes child's name) |
| naturalistic | Naturalistic fire sounds (glass breaking, fire sounds) |
| strobe | Strobe light (177-420 candela) |
| bed_shaker | Bed shaker (T-3 pulse or intermittent) |
| pillow_shaker | Pillow shaker (T-3 pulse) |

## Awakening Matrix ‡

Blank cells = unmeasured (honest absence).

| Signal | Population | P(awaken) | Intensity | T-awaken | Note |
|---|---|---|---|---|---|
| tone_high | children_5_10 | 0.67 [0.57–0.78] | 89 | — |  |
| tone_low | children_5_10 | 0.96 | 89 | — |  |
| voice_basic | children_5_10 | 0.97 | 89 | — |  |
| voice_parent | children_6_12 | 1.0 | 100 | 20 |  |
| tone_high | children_6_12 | 1.0 | 100 | 180 |  |
| tone_high | children_6_17 | 0.22 [0.15–0.3] | 60 | — |  |
| naturalistic | adults_18_25 | 1.0 | 95 | — | AAT ~50.0 dBA; 100% at or before 95 dBA |
| tone_high | adults_30_59 | 1.0 | 60 | max 32s |  |
| tone_high | young_adults | 1.0 | 95 | — | threshold 82-101 dBA by sleep stage and age |
| tone_low | elderly_65_83 | 0.99 | 50 | — | threshold ~48.0 dBA mean (T-3 mixed frequency) |
| voice_basic | elderly_65_83 | 0.97 | 56 | — | threshold ~55.9 dBA mean (PV male voice) |
| tone_high | elderly_65_83 | 0.99 | 64 | — | threshold ~63.7 dBA mean (T-3 high freq) |
| tone_high | hearing_impaired | 1.0 | 75 | — |  |
| strobe | hearing_impaired | 0.68 | — | — | at 420 cd (maximum tested intensity) |
| bed_shaker | hearing_impaired | 0.93 | — | — |  |
| bed_shaker | deaf | 0.97 | — | — |  |
| pillow_shaker | hearing_impaired | 0.97 | — | — |  |
| tone_high | deaf | 0.0 | — | — |  |
| tone_low | deaf | 0.11 | — | — |  |

## BAC Effects ‡

| BAC | Signal | Effect |
|---|---|---|
| 0.05 | — | time_to_awaken_x2 |
| 0.05 | tone_low | no_degradation |
| 0.05 | strobe | p_awaken_0.68 |
| 0.05 | bed_shaker | p_awaken_0.75 |
