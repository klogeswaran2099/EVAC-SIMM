EVAC-SIM Parameter Change Control Log

This document records every change to safety-relevant parameters under theAppendix D procedure (spec v1.1). No parameter may change without an entryhere.
Procedure (Appendix D, normative)

Every parameter change requires:

    Propose — parameter, old value, new value, affected sections
    Evidence — verbatim quotation from the primary source (archived indocs/sources/)
    Conservatism analysis — signed statement of the direction of changeon predicted evacuation time / occupant load / capacity
    Regression — update tests/ golden values; full V&V battery re-runif the parameter is calibration-relevant
    Review — second reviewer sign-off (recorded below)
    Promote — provenance tag updated; spec tables regenerated; change-logentry with old/new/provenance

Change Log
v1.1 (2026-08-28) — Extraction Campaign Consolidation

The following changes were made during the SFPE Handbook extraction campaign(all documented in spec v1.1 Appendix F):
#	File	Parameter	Old (v1.0)	New (v1.1)	Direction	Source
1	sfpe.toml	door BL	0.0 m	0.15 m/side	Non-conservative error fixed (−27–33% door capacity)	Table 59.1 [P1]
2	sfpe.toml	stair k (7.5/10)	0.85	1.00	Conservative-wrong corrected	Table 59.2 [P1]
3	sfpe.toml	stair k (7/11)	1.00	1.08	Conservative-wrong corrected	Table 59.2 [P1]
4	sfpe.toml	ramp k	1.10	1.40	Unsourced value corrected to corridor class	Table 59.2 [P1]
5	profiles.toml	wheelchair_manual level	0.80±0.10	0.70±0.30 [0.30,1.30]	Wider trunc; slightly lower mean	Boyce [P2]
6	profiles.toml	elderly stair_down	0.45±0.10	0.50±0.18 [0.18,0.85]	Distribution honesty	Kuligowski/Fujiyama [P2]
7	profiles.toml	child_6_12 stair_down	0.55±0.12	0.65±0.20 [0.30,1.10]	Non-conservative but data-forced	Capote [P2]
8	premovement.toml	adult pre-movement	Single lognormal (med 60s)	Occupancy × alarm-quality model	Replaces drill-condition universal	Tables 64.4–64.12 [P2]
9	sfpe.toml	safety margins	door 85%, stair 80%, corridor 85%	REMOVED → ε′ framework	Unsourced, mechanism-confused	Eqs. 59.17–59.21 [P1]
10	sleeping.toml	sleeping multiplier	×2.0 flat	Arousal + preparation model	Mechanism error fixed	Table 64.13 [P2]

Reviewer: AI review session with primary source in hand (solo projectprotocol: second reviewer is a fresh-session review with the source).

Regression tests updated: Golden Example 1 & 2 (unchanged — verifiedagainst source arithmetic). Must-fail tests updated to include v4.5 tableand v4.3 quartic.
Template for future entries:

### YYYY-MM-DD — Brief description| Parameter | Old | New | Direction ||---|---|---|---|| file.toml::section.key | old_value | new_value | conservative/non-conservative |**Evidence:** [Verbatim quote from primary source, archived in docs/sources/]**Conservatism analysis:** [Direction of change and rationale]**Regression:** [Tests updated / re-run]**Reviewer:** [Name / session ID]