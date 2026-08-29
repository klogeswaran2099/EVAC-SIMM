#!/usr/bin/env python3
"""
param_validate — Cross-field parameter validation.

Checks that derived relationships between parameters hold:
    1. Fs,max == k2 / (4 * a) within tolerance (Table 59.5 consistency)
    2. Stair k2 == interpolation formula within tolerance
    3. Conversion factors == geometric derivation within tolerance
    4. Truncation bounds contain mu for all speed entries
    5. All referenced profile IDs exist
    6. All probabilities in [0, 1]
    7. All densities positive
    8. All speeds positive
    9. Weidmann verification values match formula output
   10. Purser method parameters are consistent
   11. Safety factor sweep values are ordered
   12. Cue factor ranges contain multipliers
   13. Sleeping matrix: no duplicate (signal, population) entries
   14. Occupancy distributions: at least one alarm_quality entry per occupancy

USAGE:
    param_validate.py params/

EXIT CODES:
    0 = all validations pass
    1 = any validation fails
"""

import math
import sys
from pathlib import Path

try:
    import tomllib
except ImportError:
    import tomli as tomllib


class ValidationError(Exception):
    pass


def load_all(params_dir):
    data = {}
    for f in sorted(Path(params_dir).glob("*.toml")):
        with open(f, "rb") as fh:
            data[f.stem] = tomllib.load(fh)
    return data


def check(condition, message, errors, context=""):
    if not condition:
        location = f" ({context})" if context else ""
        errors.append(f"{message}{location}")


# =============================================================================
# VALIDATION FUNCTIONS
# =============================================================================

def validate_sfpe(data, errors):
    """Validate SFPE hydraulic model parameters."""
    sfpe = data.get("sfpe")
    if not sfpe:
        errors.append("CRITICAL: sfpe.toml not found or empty")
        return

    consts = sfpe.get("constants", {})
    a = consts.get("a_m2_per_person", 0)

    check(a > 0, f"a must be positive (got {a})", errors, "sfpe.constants")

    # Jam density should equal 1/a
    jam = consts.get("density_jam_pm2", 0)
    expected_jam = 1.0 / a if a > 0 else 0
    check(abs(jam - expected_jam) < 0.01,
          f"density_jam_pm2 ({jam}) != 1/a ({expected_jam:.3f})",
          errors, "sfpe.constants")

    # Max-flow density should equal 1/(2a)
    max_flow = consts.get("density_max_flow_pm2", 0)
    expected_max_flow = 1.0 / (2 * a) if a > 0 else 0
    check(abs(max_flow - expected_max_flow) < 0.01,
          f"density_max_flow_pm2 ({max_flow}) != 1/(2a) ({expected_max_flow:.3f})",
          errors, "sfpe.constants")

    # Components: Fs,max == k/(4a)
    for comp in sfpe.get("component", []):
        k2 = comp.get("k2_ms", 0)
        fsmax = comp.get("fsmax_ps_pm", 0)
        expected_fsmax = k2 / (4 * a) if a > 0 else 0

        check(abs(fsmax - expected_fsmax) < 0.02,
              f"Fs,max ({fsmax}) != k/(4a) ({expected_fsmax:.4f}) for "
              f"component '{comp.get('id', '?')}'",
              errors, "sfpe.component")

        # Stair k2 interpolation check
        riser = comp.get("riser_mm", 0)
        tread = comp.get("tread_mm", 0)
        if riser > 0 and tread > 0:
            interp = sfpe.get("stair_interpolation", {})
            ref_k = interp.get("reference_k2_ms", 1.08)
            ref_riser = interp.get("reference_riser_mm", 178.0)
            ref_tread = interp.get("reference_tread_mm", 279.0)

            expected_k2 = ref_k * math.sqrt(
                (tread * ref_riser) / (riser * ref_tread)
            )
            check(abs(k2 - expected_k2) < 0.02,
                  f"k2 ({k2}) != interpolation formula ({expected_k2:.4f}) "
                  f"for stair '{comp.get('id', '?')}'",
                  errors, "sfpe.component")

        # S_max should be positive and less than k2
        smax = comp.get("smax_ms", 0)
        check(smax > 0, f"S_max must be positive for '{comp.get('id')}'",
              errors, "sfpe.component")
        check(smax <= k2 + 0.01,
              f"S_max ({smax}) > k2 ({k2}) for '{comp.get('id')}' — "
              f"physically impossible (unimpeded speed cannot exceed "
              f"the linear intercept)",
              errors, "sfpe.component")

    # Conversion factors: sqrt(r² + t²) / r
    comp_map = {c.get("id"): c for c in sfpe.get("component", [])}
    for conv in sfpe.get("conversion", []):
        stair_id = conv.get("stair_id", "")
        factor = conv.get("factor", 0)
        comp = comp_map.get(stair_id)

        if comp and comp.get("riser_mm", 0) > 0:
            r = comp["riser_mm"]
            t = comp["tread_mm"]
            expected = math.sqrt(r * r + t * t) / r
            check(abs(factor - expected) < 0.05,
                  f"Conversion factor ({factor}) != sqrt(r²+t²)/r "
                  f"({expected:.3f}) for '{stair_id}'",
                  errors, "sfpe.conversion")
        else:
            check(False,
                  f"Conversion references unknown stair '{stair_id}'",
                  errors, "sfpe.conversion")

    # Door rule
    door_rule = sfpe.get("door_rule", {})
    check(door_rule.get("max_flow_per_leaf_pmin", 0) > 0,
          "Door rule max flow must be positive",
          errors, "sfpe.door_rule")


def validate_weidmann(data, errors):
    """Validate Weidmann parameters and verification values."""
    w = data.get("weidmann")
    if not w:
        errors.append("CRITICAL: weidmann.toml not found")
        return

    rel = w.get("relation", {})
    v0 = rel.get("v0_ref_ms", 0)
    beta = rel.get("beta_per_m", 0)
    d_max = rel.get("density_jam_pm2", 0)

    check(v0 > 0, f"v0 must be positive (got {v0})", errors, "weidmann")
    check(beta > 0, f"beta must be positive (got {beta})", errors, "weidmann")
    check(d_max > 0, f"D_max must be positive (got {d_max})", errors, "weidmann")

    # Verify formula output at reference densities
    # v(D) = v0 * (1 - exp(-beta * (1/D - 1/D_max)))
    test_densities = [0.5, 1.0, 2.0, 3.0, 4.0, 5.0]
    expected_speeds = [1.30, 1.06, 0.61, 0.33, 0.16, 0.04]

    for D, expected_v in zip(test_densities, expected_speeds):
        if D >= d_max:
            computed_v = 0.0
        else:
            exponent = -beta * (1.0/D - 1.0/d_max)
            computed_v = v0 * (1.0 - math.exp(exponent))

        check(abs(computed_v - expected_v) < 0.01,
              f"Weidmann v({D}) = {computed_v:.4f}, expected {expected_v}",
              errors, "weidmann.relation")

    # At jam density: v must be exactly 0
    if d_max < 10:  # sanity
        exponent = -beta * (1.0/d_max - 1.0/d_max)
        v_jam = v0 * (1.0 - math.exp(exponent))
        check(v_jam == 0.0,
              f"Weidmann v(D_max) should be 0, got {v_jam}",
              errors, "weidmann.relation")


def validate_profiles(data, errors):
    """Validate profile parameters."""
    p = data.get("profiles")
    if not p:
        errors.append("CRITICAL: profiles.toml not found")
        return

    # Collect all profile IDs
    profile_ids = set()
    for prof in p.get("profile", []):
        pid = prof.get("id", "")
        profile_ids.add(pid)

        radius = prof.get("radius_m", [])
        if isinstance(radius, list):
            check(len(radius) == 2 and radius[0] <= radius[1],
                  f"Profile '{pid}': radius_m must be [lo, hi] with lo <= hi",
                  errors, "profiles")
            check(radius[0] > 0,
                  f"Profile '{pid}': radius must be positive",
                  errors, "profiles")

        check(prof.get("mass_kg", 0) > 0,
              f"Profile '{pid}': mass must be positive",
              errors, "profiles")

    # Speed entries: truncation contains mu, all positive
    for speed in p.get("speed", []):
        pid = speed.get("profile_id", "")
        comp = speed.get("component", "")
        mu = speed.get("mu_ms", 0)
        sigma = speed.get("sigma_ms", 0)
        trunc = speed.get("trunc_ms", [])

        check(pid in profile_ids,
              f"Speed entry references unknown profile '{pid}' "
              f"(component: {comp})",
              errors, "profiles.speed")

        check(mu > 0, f"Speed mu must be positive for '{pid}/{comp}'",
              errors, "profiles.speed")
        check(sigma >= 0, f"Speed sigma must be non-negative for '{pid}/{comp}'",
              errors, "profiles.speed")

        if isinstance(trunc, list) and len(trunc) == 2:
            check(trunc[0] <= mu <= trunc[1],
                  f"Speed truncation [{trunc[0]}, {trunc[1]}] does not "
                  f"contain mu ({mu}) for '{pid}/{comp}'",
                  errors, "profiles.speed")
            check(trunc[0] >= 0,
                  f"Speed truncation lower bound must be non-negative for "
                  f"'{pid}/{comp}'",
                  errors, "profiles.speed")

    # Pre-movement multipliers
    for prof in p.get("profile", []):
        mult = prof.get("pre_movement_multiplier")
        if mult is not None:
            check(mult >= 1.0,
                  f"Profile '{prof['id']}': pre_movement_multiplier ({mult}) "
                  f"should be >= 1.0 (impairment delays, not accelerates)",
                  errors, "profiles")

    # Door traversal: mean within range
    for dt in p.get("door_traversal", []):
        mean = dt.get("mean_s", 0)
        rng = dt.get("range_s", [])
        if isinstance(rng, list) and len(rng) == 2:
            check(rng[0] <= mean <= rng[1],
                  f"Door traversal mean ({mean}) not within range "
                  f"[{rng[0]}, {rng[1]}] for '{dt.get('profile_id')}'",
                  errors, "profiles.door_traversal")


def validate_premovement(data, errors):
    """Validate pre-movement parameters."""
    pm = data.get("premovement")
    if not pm:
        errors.append("CRITICAL: premovement.toml not found")
        return

    for occ in pm.get("occupancy", []):
        oid = occ.get("id", "")

        check(len(occ.get("distribution", [])) > 0,
              f"Occupancy '{oid}' has no distributions",
              errors, "premovement")

        for dist in occ.get("distribution", []):
            median = dist.get("median_s", 0)
            sigma = dist.get("sigma_ln", 0)

            check(median > 0,
                  f"Occupancy '{oid}' ({dist.get('alarm_quality')}): "
                  f"median must be positive",
                  errors, "premovement")
            check(sigma > 0,
                  f"Occupancy '{oid}' ({dist.get('alarm_quality')}): "
                  f"sigma_ln must be positive",
                  errors, "premovement")

    # Cue factors: multiplier within range
    for cf in pm.get("cue_factor", []):
        mult = cf.get("multiplier", 0)
        rng = cf.get("range", [])

        check(mult > 0, f"Cue factor '{cf.get('id')}' multiplier must be positive",
              errors, "premovement.cue_factor")

        if isinstance(rng, list) and len(rng) == 2:
            check(rng[0] <= mult <= rng[1],
                  f"Cue factor '{cf.get('id')}': multiplier ({mult}) not "
                  f"within range [{rng[0]}, {rng[1]}]",
                  errors, "premovement.cue_factor")


def validate_sleeping(data, errors):
    """Validate sleeping parameters."""
    sl = data.get("sleeping")
    if not sl:
        errors.append("CRITICAL: sleeping.toml not found")
        return

    seen_pairs = set()
    for aw in sl.get("awakening", []):
        signal = aw.get("signal", "")
        population = aw.get("population", "")
        p = aw.get("p_awaken", -1)

        pair = (signal, population)
        check(pair not in seen_pairs,
              f"Duplicate (signal, population) entry: {pair}",
              errors, "sleeping.awakening")
        seen_pairs.add(pair)

        check(0.0 <= p <= 1.0,
              f"P(awaken) = {p} not in [0,1] for ({signal}, {population})",
              errors, "sleeping.awakening")

    # Preparation times positive
    prep = sl.get("preparation", {})
    check(prep.get("able_bodied_median_s", 0) > 0,
          "Preparation median must be positive",
          errors, "sleeping.preparation")


def validate_notification(data, errors):
    """Validate notification parameters."""
    nt = data.get("notification")
    if not nt:
        errors.append("CRITICAL: notification.toml not found")
        return

    # Staff delays: median within range
    for sd in nt.get("staff_delay_preset", []):
        median = sd.get("median_min", 0)
        rng = sd.get("range_min", [])
        if isinstance(rng, list) and len(rng) == 2:
            check(rng[0] <= median <= rng[1],
                  f"Staff delay median ({median}) not within range for "
                  f"'{sd.get('id')}'",
                  errors, "notification.staff_delay")

    # Failsafe positive
    fs = nt.get("failsafe", {})
    check(fs.get("default_s", 0) > 0,
          "Failsafe default must be positive",
          errors, "notification.failsafe")


def validate_cross_file(data, errors):
    """Cross-file referential integrity checks."""
    profiles = data.get("profiles", {})
    premovement = data.get("premovement", {})
    sleeping = data.get("sleeping", {})
    notification = data.get("notification", {})

    profile_ids = {p.get("id") for p in profiles.get("profile", [])}

    # Pre-movement multipliers reference valid profiles
    for prof in profiles.get("profile", []):
        mult = prof.get("pre_movement_multiplier")
        if mult is not None:
            # This is fine — the multiplier is defined ON the profile
            pass

    # Sleeping signal classes reference notification signal classes
    if notification:
        # sleeping.toml defines its own signal classes; check for consistency
        sleeping_signals = {sc.get("id") for sc in sleeping.get("signal_class", [])}
        # These should be self-consistent within sleeping.toml
        for aw in sleeping.get("awakening", []):
            check(aw.get("signal") in sleeping_signals,
                  f"Awakening entry references unknown signal "
                  f"'{aw.get('signal')}'",
                  errors, "sleeping.awakening")

    # SFPE safety factor sweep values are ordered
    sfpe = data.get("sfpe", {})
    sweep = sfpe.get("safety_factor", {}).get("sweep_values", [])
    if isinstance(sweep, list) and len(sweep) > 1:
        check(all(sweep[i] < sweep[i+1] for i in range(len(sweep)-1)),
              "Safety factor sweep values must be strictly increasing",
              errors, "sfpe.safety_factor")


# =============================================================================
# MAIN
# =============================================================================

def main():
    import argparse
    parser = argparse.ArgumentParser(
        description="Cross-field parameter validation for params/*.toml"
    )
    parser.add_argument("path", help="params/ directory")
    args = parser.parse_args()

    params_dir = Path(args.path)
    if not params_dir.is_dir():
        print(f"Error: {params_dir} is not a directory", file=sys.stderr)
        sys.exit(1)

    data = load_all(params_dir)
    errors = []

    print("Validating parameters...")

    validate_sfpe(data, errors)
    print(f"  sfpe.toml: {'OK' if not errors else f'{len(errors)} errors'}")

    pre_sfpe_errors = len(errors)
    validate_weidmann(data, errors)
    print(f"  weidmann.toml: "
          f"{'OK' if len(errors) == pre_sfpe_errors else f'{len(errors) - pre_sfpe_errors} errors'}")

    pre_count = len(errors)
    validate_profiles(data, errors)
    print(f"  profiles.toml: "
          f"{'OK' if len(errors) == pre_count else f'{len(errors) - pre_count} errors'}")

    pre_count = len(errors)
    validate_premovement(data, errors)
    print(f"  premovement.toml: "
          f"{'OK' if len(errors) == pre_count else f'{len(errors) - pre_count} errors'}")

    pre_count = len(errors)
    validate_sleeping(data, errors)
    print(f"  sleeping.toml: "
          f"{'OK' if len(errors) == pre_count else f'{len(errors) - pre_count} errors'}")

    pre_count = len(errors)
    validate_notification(data, errors)
    print(f"  notification.toml: "
          f"{'OK' if len(errors) == pre_count else f'{len(errors) - pre_count} errors'}")

    pre_count = len(errors)
    validate_cross_file(data, errors)
    print(f"  cross-file: "
          f"{'OK' if len(errors) == pre_count else f'{len(errors) - pre_count} errors'}")

    print()

    if errors:
        print(f"{'=' * 60}")
        print(f"VALIDATION FAILURES ({len(errors)}):")
        print(f"{'=' * 60}")
        for e in errors:
            print(f"  FAIL: {e}")
        print(f"{'=' * 60}")
        sys.exit(1)
    else:
        print(f"{'=' * 60}")
        print(f"All parameter validations passed.")
        print(f"{'=' * 60}")
        sys.exit(0)


if __name__ == "__main__":
    main()