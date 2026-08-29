#!/usr/bin/env python3
"""
gentables — Generate spec reference tables from params/*.toml

THE GENERATED-TABLES RULE (spec v1.1 §1.2.2):
    "All spec tables are generated from params/*.toml by tools/gentables.
     Hand-edits are defects; CI enforces by regeneration diff."

USAGE:
    gentables                          # generate to ./docs/generated/
    gentables --params ./params       # specify parameter directory
    gentables --out ./docs/gen        # specify output directory
    gentables --check                 # CI mode: diff check, exit 1 on change

OUTPUTS:
    sfpe_tables.md           — Tables 59.1-59.5 renderings
    profile_tables.md        — Geometry and speed distributions
    premovement_tables.md    — Occupancy distributions and cue factors
    sleeping_tables.md       — Arousal matrix
    notification_tables.md   — Staff delays, failsafe, message grading
    codes_tables.md          — Code parameters (with PENDING banner)
    preset_catalog.md        — Preset library by life-safety challenge
    provenance_report.md     — P1/P2/P3 tag census per file
    quarantine_report.md     — Items with pending verification

PROVENANCE GLYPHS:
    †  = P1 (primary source in hand)
    ‡  = P2 (secondary-source consistent, pending primary verification)
    §  = P3 (engineering judgment, flagged)
    ¶  = P2-pending (extraction not yet performed)
"""
import sys
import os
# Force UTF-8 output on Windows
if sys.platform == "win32":
    os.environ["PYTHONIOENCODING"] = "utf-8"

import argparse
import re
from pathlib import Path

try:
    import tomllib  # Python 3.11+
except ImportError:
    try:
        import tomli as tomllib
    except ImportError:
        print("Error: Python 3.11+ required (tomllib), or install tomli",
              file=sys.stderr)
        sys.exit(1)


PROVENANCE_GLYPHS = {
    "P1": "†",
    "P2": "‡",
    "P3": "§",
    "P2-pending": "¶",
}

PROVENANCE_PATTERN = re.compile(
    r"#\s*\[Provenance\]\s*(P2-pending|P1|P2|P3)\s*\((.+?)\)",
    re.IGNORECASE
)
SOURCE_PATTERN = re.compile(r"#\s*\[Source\]\s*(.+)")
SAMPLE_PATTERN = re.compile(r"#\s*\[P\]\s*(.+)")
EVENT_PATTERN = re.compile(r"#\s*\[N\]\s*(.+)")


def load_params(params_dir):
    """Load all TOML files from params directory."""
    data = {}
    for toml_file in sorted(params_dir.glob("*.toml")):
        with open(toml_file, "rb") as f:
            data[toml_file.stem] = tomllib.load(f)
    return data


def extract_provenance(text):
    """Parse provenance comments from TOML source text."""
    entries = []
    current = {}

    for line in text.splitlines():
        stripped = line.strip()

        if stripped.startswith("#"):
            m = PROVENANCE_PATTERN.match(stripped)
            if m:
                if current:
                    entries.append(current)
                current = {
                    "tag": m.group(1).title(),
                    "locator": m.group(2).strip(),
                    "line": None,
                }
                continue

            m = SOURCE_PATTERN.match(stripped)
            if m and current:
                current["source"] = m.group(1).strip()
                continue

            m = SAMPLE_PATTERN.match(stripped)
            if m and current:
                current["sample"] = m.group(1).strip()
                continue

            m = EVENT_PATTERN.match(stripped)
            if m and current:
                current["event_type"] = m.group(1).strip()
                continue

        elif current:
            # First non-comment line after a provenance block: attach
            current["line"] = stripped
            entries.append(current)
            current = {}

    if current:
        entries.append(current)

    return entries


def count_provenance(entries):
    counts = {"P1": 0, "P2": 0, "P3": 0, "P2-Pending": 0}
    for e in entries:
        tag = e.get("tag", "")
        if tag in counts:
            counts[tag] += 1
    return counts


# =============================================================================
# TABLE GENERATORS
# =============================================================================

def gen_sfpe_tables(data, params_dir):
    sfpe = data.get("sfpe", {})
    lines = []
    lines.append("# SFPE Hydraulic Model Tables (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append(f"Generated from: `params/sfpe.toml`")
    lines.append(f"Source: SFPE Handbook 5th Ed., Ch. 59 (Gwynne & Rosenbaum 2016) †")
    lines.append("")

    # Constants
    consts = sfpe.get("constants", {})
    lines.append("## Constants (Eq. 59.5) †")
    lines.append("")
    lines.append("| Parameter | Value |")
    lines.append("|---|---|")
    lines.append(f"| a (space requirement) | {consts.get('a_m2_per_person', '?')} m²/person |")
    lines.append(f"| Unimpeded density threshold | {consts.get('density_unimpeded_pm2', '?')} p/m² |")
    lines.append(f"| Jam density | {consts.get('density_jam_pm2', '?')} p/m² |")
    lines.append(f"| Max-flow density | {consts.get('density_max_flow_pm2', '?')} p/m² |")
    lines.append("")

    # Design guidance
    dg = sfpe.get("design_guidance", {})
    lines.append("## Design Guidance †")
    lines.append("")
    lines.append("| Parameter | Value |")
    lines.append("|---|---|")
    lines.append(f"| Design max density | {dg.get('density_design_max_pm2', '?')} p/m² |")
    lines.append(f"| Crush warning density | {dg.get('density_crush_warn_pm2', '?')} p/m² |")
    lines.append("")

    # Boundary layers
    lines.append("## Boundary Layer Widths (Table 59.1) †")
    lines.append("")
    lines.append("| Component | BL (in.) | BL (m) | Note |")
    lines.append("|---|---|---|---|")
    for bl in sfpe.get("boundary_layer", []):
        note = bl.get("note", "")
        lines.append(f"| {bl['label']} | {bl['inches']} | {bl['meters']} | {note} |")
    lines.append("")

    # Components
    lines.append("## Component Speed Constants (Tables 59.2, 59.4, 59.5) †")
    lines.append("")
    lines.append("| Component | k (m/s) | S_max (m/s) | Fs,max (p/s/m) |")
    lines.append("|---|---|---|---|")
    for comp in sfpe.get("component", []):
        lines.append(
            f"| {comp['label']} | {comp['k2_ms']} | "
            f"{comp['smax_ms']} | {comp['fsmax_ps_pm']} |"
        )
    lines.append("")

    # Conversions
    lines.append("## Rise-to-Travel Conversion (Table 59.3) †")
    lines.append("")
    lines.append("| Stair | Factor |")
    lines.append("|---|---|")
    for conv in sfpe.get("conversion", []):
        lines.append(f"| {conv['stair_id']} | {conv['factor']} |")
    lines.append("")

    # Door rule
    door = sfpe.get("door_rule", {})
    lines.append("## Door Mechanism Rule †")
    lines.append("")
    lines.append(
        f"Maximum flow per leaf (not held open): **{door.get('max_flow_per_leaf_pmin', '?')} p/min** †"
    )
    lines.append("")

    # Purser method
    purser = sfpe.get("purser_method", {})
    lines.append("## Purser Method Parameters †")
    lines.append("")
    lines.append("| Parameter | Value |")
    lines.append("|---|---|")
    lines.append(f"| tp_e99 multiplier range | {purser.get('tp_e99_multiplier_min', '?')}–{purser.get('tp_e99_multiplier_max', '?')} × mean |")
    lines.append(f"| tp_e1 fallback | {purser.get('tp_e1_fallback', '?')} |")
    lines.append(f"| Distribution | {purser.get('distribution', '?')} |")
    lines.append("")

    return "\n".join(lines)


def gen_profile_tables(data, params_dir):
    profiles = data.get("profiles", {})
    lines = []
    lines.append("# Occupant Profile Tables (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append(f"Generated from: `params/profiles.toml`")
    lines.append("")

    # Profile geometry
    lines.append("## Profile Geometry ‡")
    lines.append("")
    lines.append("| Profile | Radius (m) | Footprint | Mass (kg) | Egress Class | Stairs? |")
    lines.append("|---|---|---|---|---|---|")
    for p in profiles.get("profile", []):
        radius = p.get("radius_m", "?")
        if isinstance(radius, list):
            radius_str = f"{radius[0]}–{radius[1]}"
        else:
            radius_str = str(radius)
        stairs = "Yes" if p.get("stairs_allowed") else "**No**"
        lines.append(
            f"| {p['label']} | {radius_str} | {p.get('footprint', '?')} | "
            f"{p.get('mass_kg', '?')} | {p.get('egress_class', '?')} | {stairs} |"
        )
    lines.append("")

    # Speed distributions
    lines.append("## Speed Distributions ‡")
    lines.append("")
    lines.append("Truncated normal (μ ± σ, [lo, hi]) — sampled per agent.")
    lines.append("")
    lines.append("| Profile | Component | μ (m/s) | σ | Truncation |")
    lines.append("|---|---|---|---|---|")
    for s in profiles.get("speed", []):
        trunc = s.get("trunc_ms", "?")
        if isinstance(trunc, list):
            trunc_str = f"[{trunc[0]}, {trunc[1]}]"
        else:
            trunc_str = str(trunc)
        lines.append(
            f"| {s['profile_id']} | {s['component']} | {s['mu_ms']} | "
            f"{s['sigma_ms']} | {trunc_str} |"
        )
    lines.append("")

    # Door traversal
    lines.append("## Door Traversal Delays ‡")
    lines.append("")
    lines.append("| Profile | Mean (s) | Range (s) |")
    lines.append("|---|---|---|")
    for d in profiles.get("door_traversal", []):
        rng = d.get("range_s", "?")
        if isinstance(rng, list):
            rng_str = f"[{rng[0]}, {rng[1]}]"
        else:
            rng_str = str(rng)
        lines.append(f"| {d['profile_id']} | {d['mean_s']} | {rng_str} |")
    lines.append("")

    # Assisted speeds
    lines.append("## Assisted Movement Speeds ‡")
    lines.append("")
    lines.append("| Device | Component | μ (m/s) |")
    lines.append("|---|---|---|")
    for a in profiles.get("assisted_speed", []):
        lines.append(f"| {a['device']} | {a['component']} | {a['mu_ms']} |")
    lines.append("")

    # Packing
    packing = profiles.get("packing", {})
    lines.append("## Packing Limits (validation constraint)")
    lines.append("")
    lines.append(f"Formula: {packing.get('formula', '?')}")
    lines.append("")
    lines.append("| Radius (m) | Max Density (p/m²) |")
    lines.append("|---|---|")
    for pv in packing.get("reference_value", []):
        lines.append(f"| {pv['radius_m']} | {pv['density_pm2']} |")
    lines.append("")

    return "\n".join(lines)


def gen_premovement_tables(data, params_dir):
    pm = data.get("premovement", {})
    lines = []
    lines.append("# Pre-Evacuation Tables (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append(f"Generated from: `params/premovement.toml`")
    lines.append("")

    lines.append("## Occupancy Distributions ‡")
    lines.append("")
    lines.append("Lognormal (median, σ_ln) by alarm quality")
    lines.append("")
    lines.append("| Occupancy | Alarm Quality | Median (s) | σ_ln | 99th Pct (s) |")
    lines.append("|---|---|---|---|---|")
    for occ in pm.get("occupancy", []):
        for dist in occ.get("distribution", []):
            import math
            median = dist.get("median_s", 0)
            sigma = dist.get("sigma_ln", 0)
            p99 = median * math.exp(2.326 * sigma)
            lines.append(
                f"| {occ['label']} | {dist['alarm_quality']} | {median} | "
                f"{sigma} | {p99:.0f} |"
            )
    lines.append("")

    lines.append("## Cue Factors ‡")
    lines.append("")
    lines.append("Applied multiplicatively to the base distribution's median.")
    lines.append("")
    lines.append("| Factor | Multiplier | Range |")
    lines.append("|---|---|---|")
    for cf in pm.get("cue_factor", []):
        rng = cf.get("range", "?")
        if isinstance(rng, list):
            rng_str = f"[{rng[0]}, {rng[1]}]"
        else:
            rng_str = str(rng)
        lines.append(f"| {cf['label']} | {cf['multiplier']} | {rng_str} |")
    lines.append("")

    return "\n".join(lines)


def gen_sleeping_tables(data, params_dir):
    sl = data.get("sleeping", {})
    lines = []
    lines.append("# Sleeping Arousal Tables (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append(f"Generated from: `params/sleeping.toml`")
    lines.append("")

    lines.append("## Signal Classes")
    lines.append("")
    lines.append("| ID | Label |")
    lines.append("|---|---|")
    for sc in sl.get("signal_class", []):
        lines.append(f"| {sc['id']} | {sc['label']} |")
    lines.append("")

    lines.append("## Awakening Matrix ‡")
    lines.append("")
    lines.append("Blank cells = unmeasured (honest absence).")
    lines.append("")
    lines.append("| Signal | Population | P(awaken) | Intensity | T-awaken | Note |")
    lines.append("|---|---|---|---|---|---|")
    for aw in sl.get("awakening", []):
        p = aw.get("p_awaken", "?")
        if aw.get("p_awaken_range"):
            p = f"{p} [{aw['p_awaken_range'][0]}–{aw['p_awaken_range'][1]}]"
        intensity = aw.get("intensity_dba", "—")
        t_awaken = aw.get("time_to_awaken_median_s", "—")
        if aw.get("time_to_awaken_max_s"):
            t_awaken = f"max {aw['time_to_awaken_max_s']}s"
        note = aw.get("note", "")
        lines.append(
            f"| {aw['signal']} | {aw['population']} | {p} | "
            f"{intensity} | {t_awaken} | {note} |"
        )
    lines.append("")

    lines.append("## BAC Effects ‡")
    lines.append("")
    lines.append("| BAC | Signal | Effect |")
    lines.append("|---|---|---|")
    for be in sl.get("bac_effect", []):
        sig = be.get("signal_class", "—")
        lines.append(f"| {be['bac']} | {sig} | {be['effect']} |")
    lines.append("")

    return "\n".join(lines)


def gen_notification_tables(data, params_dir):
    nt = data.get("notification", {})
    lines = []
    lines.append("# Notification Tables (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append(f"Generated from: `params/notification.toml`")
    lines.append("")

    lines.append("## Staff Delay Presets ‡")
    lines.append("")
    lines.append("| Preset | Median (min) | Range (min) |")
    lines.append("|---|---|---|")
    for sd in nt.get("staff_delay_preset", []):
        rng = sd.get("range_min", "?")
        if isinstance(rng, list):
            rng_str = f"[{rng[0]}, {rng[1]}]"
        else:
            rng_str = str(rng)
        lines.append(f"| {sd['label']} | {sd['median_min']} | {rng_str} |")
    lines.append("")

    fs = nt.get("failsafe", {})
    lines.append("## Failsafe †")
    lines.append("")
    lines.append(f"Default timeout: **{fs.get('default_s', '?')} s** †")
    lines.append("")

    lines.append("## Message Grades †")
    lines.append("")
    lines.append("| Grade | Five W's |")
    lines.append("|---|---|")
    for mg in nt.get("message_grade", []):
        fw = mg.get("five_w", [])
        fw_str = ", ".join(fw) if fw else "*(none)*"
        lines.append(f"| {mg['label']} | {fw_str} |")
    lines.append("")

    return "\n".join(lines)


def gen_codes_tables(data, params_dir):
    codes = data.get("codes", {})
    lines = []
    lines.append("# Code Parameter Tables (GENERATED — DO NOT EDIT)")
    lines.append("")

    extraction_status = codes.get("meta", {}).get("extraction_status", "?")
    if extraction_status == "PENDING":
        lines.append("⚠⚠⚠ **VALUES PENDING PRIMARY-SOURCE EXTRACTION** ⚠⚠⚠")
        lines.append("")
        lines.append("All values are P2-pending. Compliance output is barred")
        lines.append("from citation strings until extraction is complete.")
        lines.append("")

    lines.append(f"Generated from: `params/codes.toml`")
    lines.append("")

    lines.append("## NFPA 101 (2024) Occupant Load Factors ¶")
    lines.append("")
    lines.append("| Occupancy | ft²/person | m²/person | Basis |")
    lines.append("|---|---|---|---|")
    for olf in codes.get("nfpa_olf", []):
        lines.append(
            f"| {olf['label']} | {olf['ft2pp']} | {olf['m2pp']} | {olf['basis']} |"
        )
    lines.append("")

    lines.append("## IBC (2021) Occupant Load Factors ¶")
    lines.append("")
    lines.append("| Occupancy | ft²/person | m²/person | Basis |")
    lines.append("|---|---|---|---|")
    for olf in codes.get("ibc_olf", []):
        lines.append(
            f"| {olf['label']} | {olf['ft2pp']} | {olf['m2pp']} | {olf['basis']} |"
        )
    lines.append("")

    return "\n".join(lines)


def gen_preset_catalog(data, params_dir):
    presets = data.get("presets", {})
    lines = []
    lines.append("# Preset Catalog (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append(f"Generated from: `params/presets.toml`")
    lines.append("")
    lines.append("Organized by life-safety challenge (Ch. 57 methodology).")
    lines.append("")

    for p in presets.get("preset", []):
        lines.append(f"## {p.get('description', p['id'])}")
        lines.append("")
        lines.append(f"- **ID:** `{p['id']}`")
        lines.append(f"- **Challenge:** `{p['challenge']}`")
        if "expected_outcome" in p:
            lines.append(f"- **Expected outcome:** {p['expected_outcome']}")
        fire = p.get("fire", {})
        if fire:
            lines.append(f"- **Fire scenario:** {fire}")
        occ = p.get("occupant", {})
        if occ:
            lines.append(f"- **Occupant scenario:** {occ}")
        lines.append("")

    return "\n".join(lines)


def gen_provenance_report(data, params_dir):
    lines = []
    lines.append("# Provenance Census Report (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append(
        "Tag counts per parameter file. Any § (P3) or ¶ (P2-pending) in a "
        "table used by compliance-labeled output **blocks** that output."
    )
    lines.append("")

    lines.append("| File | P1 † | P2 ‡ | P3 § | P2-pending ¶ | Total |")
    lines.append("|---|---|---|---|---|---|")

    total_counts = {"P1": 0, "P2": 0, "P3": 0, "P2-Pending": 0}

    for toml_file in sorted(params_dir.glob("*.toml")):
        text = toml_file.read_text()
        entries = extract_provenance(text)
        counts = count_provenance(entries)
        total = sum(counts.values())
        for k, v in counts.items():
            total_counts[k] += v
        lines.append(
            f"| `{toml_file.name}` | {counts['P1']} | {counts['P2']} | "
            f"{counts['P3']} | {counts['P2-Pending']} | {total} |"
        )

    grand_total = sum(total_counts.values())
    lines.append(
        f"| **TOTAL** | **{total_counts['P1']}** | **{total_counts['P2']}** | "
        f"**{total_counts['P3']}** | **{total_counts['P2-Pending']}** | **{grand_total}** |"
    )
    lines.append("")

    # P3 detail
    lines.append("## P3 Items (barred from compliance output)")
    lines.append("")
    p3_found = False
    for toml_file in sorted(params_dir.glob("*.toml")):
        text = toml_file.read_text()
        entries = extract_provenance(text)
        for e in entries:
            if e.get("tag") == "P3":
                p3_found = True
                src = e.get("source", "?")
                lines.append(f"- `{toml_file.name}`: {e.get('locator', '?')} — {src}")
    if not p3_found:
        lines.append("*(none)*")
    lines.append("")

    # P2-pending detail
    lines.append("## P2-Pending Items (extraction not yet performed)")
    lines.append("")
    p2p_found = False
    for toml_file in sorted(params_dir.glob("*.toml")):
        text = toml_file.read_text()
        entries = extract_provenance(text)
        for e in entries:
            if e.get("tag") == "P2-Pending":
                p2p_found = True
                lines.append(f"- `{toml_file.name}`: {e.get('locator', '?')}")
    if not p2p_found:
        lines.append("*(none)*")
    lines.append("")

    return "\n".join(lines)


def gen_quarantine_report(data, params_dir):
    lines = []
    lines.append("# Quarantine Report (GENERATED — DO NOT EDIT)")
    lines.append("")
    lines.append("Items with pending verification (photos, OCR resolution, "
                 "cross-checks). These values MUST NOT be used in "
                 "compliance-labeled output.")
    lines.append("")

    quarantine_found = False
    for toml_file in sorted(params_dir.glob("*.toml")):
        for i, line in enumerate(toml_file.read_text().splitlines(), 1):
            if "PHOTO VERIFICATION PENDING" in line:
                quarantine_found = True
                lines.append(f"- `{toml_file.name}:{i}` — photo verification pending")
            if "OCR CAUTION" in line:
                quarantine_found = True
                lines.append(f"- `{toml_file.name}:{i}` — OCR caution (verify against print)")
            if "OCR-ambiguous" in line:
                quarantine_found = True
                lines.append(f"- `{toml_file.name}:{i}` — OCR ambiguity noted")

    if not quarantine_found:
        lines.append("*(no quarantined items)*")

    lines.append("")
    return "\n".join(lines)


# =============================================================================
# MAIN
# =============================================================================

def main():
    # Force UTF-8 encoding for file writes on all platforms
    import locale
    if sys.platform == "win32":
        import io
        sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8',
                                      errors='replace')
    parser = argparse.ArgumentParser(
        description="Generate spec reference tables from params/*.toml"
    )
    parser.add_argument("--params", default="./params",
                        help="Parameter directory (default: ./params)")
    parser.add_argument("--out", default="./docs/generated",
                        help="Output directory (default: ./docs/generated)")
    parser.add_argument("--check", action="store_true",
                        help="CI mode: regenerate to temp, diff against "
                             "committed; exit 1 on any difference")
    args = parser.parse_args()

    params_dir = Path(args.params)
    out_dir = Path(args.out)

    if not params_dir.exists():
        print(f"Error: {params_dir} does not exist", file=sys.stderr)
        sys.exit(1)

    data = load_params(params_dir)

    generators = {
        "sfpe_tables.md": gen_sfpe_tables,
        "profile_tables.md": gen_profile_tables,
        "premovement_tables.md": gen_premovement_tables,
        "sleeping_tables.md": gen_sleeping_tables,
        "notification_tables.md": gen_notification_tables,
        "codes_tables.md": gen_codes_tables,
        "preset_catalog.md": gen_preset_catalog,
        "provenance_report.md": gen_provenance_report,
        "quarantine_report.md": gen_quarantine_report,
    }

    out_dir.mkdir(parents=True, exist_ok=True)

    changed = False
    for filename, generator in generators.items():
        content = generator(data, params_dir)
        outfile = out_dir / filename

        if args.check:
            if outfile.exists():
                existing = outfile.read_text()
                if existing != content:
                    print(f"CHANGED: {filename}", file=sys.stderr)
                    changed = True
                else:
                    print(f"OK: {filename}")
            else:
                print(f"NEW: {filename}", file=sys.stderr)
                changed = True
        else:
            outfile.write_text(content, encoding='utf-8')
            print(f"Generated: {outfile}")

    if args.check and changed:
        print("\nTables are out of date. Run `gentables` and commit.",
              file=sys.stderr)
        sys.exit(1)

    if args.check:
        print("\nAll tables up to date.")


if __name__ == "__main__":
    main()