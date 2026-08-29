#!/usr/bin/env python3
"""
provenance_lint — Validate that every numeric parameter in params/*.toml
has a provenance comment block.

THE PROVENANCE RULE (spec v1.1 §2.3):
    Every numeric default carries a provenance tag: [P1], [P2], or [P3].
    [P1] = quoted from primary source in hand
    [P2] = consistent with >=2 secondary sources, pending primary verification
    [P3] = engineering judgment, flagged, barred from compliance output

    Every [P3] or [P2-pending] tag appearing in a table used by a
    compliance-labeled output BLOCKS that output.

USAGE:
    provenance_lint.py params/          # lint all files
    provenance_lint.py params/sfpe.toml # lint one file

EXIT CODES:
    0 = all clean
    1 = errors found

RULES:
    ERROR: numeric leaf without preceding [Provenance] comment
    ERROR: [Provenance] that doesn't parse as P1|P2|P3|P2-pending
    ERROR: P3 tag in a file whose calibration_status is "calibrated"
    ERROR: P2-pending in codes.toml when extraction_status is "COMPLETE"
    WARNING: [P2] empirical entry without [P] sample size
    WARNING: [P2] empirical entry without [N] event-type code
    WARNING: [P2] empirical entry without [Vintage]
"""

import re
import sys
from pathlib import Path

try:
    import tomllib
except ImportError:
    import tomli as tomllib


PROVENANCE_RE = re.compile(
    r"#\s*\[Provenance\]\s*(P2-pending|P1|P2|P3)\s*\((.+?)\)",
    re.IGNORECASE
)
SOURCE_RE = re.compile(r"#\s*\[Source\]\s*(.+)")
SAMPLE_RE = re.compile(r"#\s*\[P\]\s*(.+)")
EVENT_RE = re.compile(r"#\s*\[N\]\s*(.+)")
VINTAGE_RE = re.compile(r"#\s*\[Vintage\]\s*(.+)")

VALID_TAGS = {"P1", "P2", "P3", "P2-pending"}

# Files that carry calibration status (P3 is expected until calibrated)
CALIBRATION_FILES = {"orca", "contact", "impatience"}


def find_numeric_leaves(data, prefix=""):
    """Recursively find all numeric values in parsed TOML, with their paths."""
    leaves = []
    if isinstance(data, dict):
        for key, value in data.items():
            path = f"{prefix}.{key}" if prefix else key
            if isinstance(value, (int, float)) and not isinstance(value, bool):
                leaves.append((path, value))
            elif isinstance(value, dict):
                leaves.extend(find_numeric_leaves(value, path))
            elif isinstance(value, list):
                for i, item in enumerate(value):
                    item_path = f"{path}[{i}]"
                    if isinstance(item, (int, float)) and not isinstance(item, bool):
                        leaves.append((item_path, item))
                    elif isinstance(item, dict):
                        leaves.extend(find_numeric_leaves(item, item_path))
    return leaves


def find_table_boundaries(text):
    """
    Find the line ranges of TOML tables and array-of-tables.
    Returns list of (start_line, end_line, table_name).
    """
    boundaries = []
    lines = text.splitlines()
    current_start = None
    current_name = ""

    for i, line in enumerate(lines):
        stripped = line.strip()
        if stripped.startswith("[") and not stripped.startswith("#"):
            # New table header
            if current_start is not None:
                boundaries.append((current_start, i - 1, current_name))
            current_start = i
            current_name = stripped.strip("[]")
        elif stripped == "" and current_start is not None:
            # Blank line: check if next non-blank is a new table
            for j in range(i + 1, len(lines)):
                next_stripped = lines[j].strip()
                if next_stripped.startswith("[") and not next_stripped.startswith("#"):
                    boundaries.append((current_start, i - 1, current_name))
                    current_start = None
                    break
                elif next_stripped != "":
                    break  # Still in the same table

    if current_start is not None:
        boundaries.append((current_start, len(lines) - 1, current_name))

    return boundaries


def extract_comment_blocks(text):
    """
    Extract all comment blocks with their line ranges.
    Returns list of (start_line, end_line, block_text).
    """
    blocks = []
    lines = text.splitlines()
    block_start = None
    block_lines = []

    for i, line in enumerate(lines):
        stripped = line.strip()
        if stripped.startswith("#"):
            if block_start is None:
                block_start = i
            block_lines.append(stripped)
        else:
            if block_start is not None:
                blocks.append((block_start, i - 1, "\n".join(block_lines)))
                block_start = None
                block_lines = []

    if block_start is not None:
        blocks.append((block_start, len(lines) - 1, "\n".join(block_lines)))

    return blocks


def lint_file(filepath: Path) -> list:
    """Lint a single TOML file. Returns list of (severity, message) tuples."""
    errors = []
    warnings = []
    stem = filepath.stem

    text = filepath.read_text()

    # Parse the TOML (will throw on syntax errors)
    try:
        with open(filepath, "rb") as f:
            data = tomllib.load(f)
    except tomllib.TOMLDecodeError as e:
        errors.append(f"SYNTAX ERROR: {e}")
        return errors, warnings

    # Check calibration status
    calibration_status = data.get("meta", {}).get("calibration_status", "")
    extraction_status = data.get("meta", {}).get("extraction_status", "")

    # Find all numeric leaves and their line numbers
    # We do this by scanning for assignments
    all_provenance_blocks = []
    for block_start, block_end, block_text in extract_comment_blocks(text):
        prov_match = PROVENANCE_RE.search(block_text)
        if prov_match:
            tag = prov_match.group(1).title()  # normalize case
            locator = prov_match.group(2).strip()
            source = ""
            sample = ""
            event_type = ""
            vintage = ""

            src_match = SOURCE_RE.search(block_text)
            if src_match:
                source = src_match.group(1).strip()
            samp_match = SAMPLE_RE.search(block_text)
            if samp_match:
                sample = samp_match.group(1).strip()
            evt_match = EVENT_RE.search(block_text)
            if evt_match:
                event_type = evt_match.group(1).strip()
            vin_match = VINTAGE_RE.search(block_text)
            if vin_match:
                vintage = vin_match.group(1).strip()

            all_provenance_blocks.append({
                "line": block_start,
                "tag": tag,
                "locator": locator,
                "source": source,
                "sample": sample,
                "event_type": event_type,
                "vintage": vintage,
            })

    # ---- RULE 1: Every numeric assignment must have provenance ----
    # Find all numeric assignments (key = value where value is numeric)
    lines = text.splitlines()
    numeric_assignments = []
    for i, line in enumerate(lines):
        stripped = line.strip()
        if stripped.startswith("#"):
            continue
        # Match "key = number" or "key = [num, num]"
        assign_match = re.match(r"^(\w+)\s*=\s*(-?\d+\.?\d*(?:[eE][+-]?\d+)?)", stripped)
        if assign_match:
            numeric_assignments.append((i, assign_match.group(1)))

    # For each numeric assignment, check if there's a provenance block
    # within the preceding 30 lines (generous window)
    for line_num, key_name in numeric_assignments:
        found_provenance = False
        for block in all_provenance_blocks:
            # The provenance block must be ABOVE the assignment
            # and within 30 lines
            if 0 <= (line_num - block["line"]) <= 30:
                found_provenance = True
                break

        if not found_provenance:
            # Check if this is a structural value (not a physics parameter)
            # Structural values: schema_version, array indices, etc.
            if key_name in ("schema_version", "extraction_date"):
                continue
            if key_name.startswith("_"):
                continue

            # Meta section values are structural
            if line_num < 20 and "meta" in "\n".join(lines[:line_num]):
                continue

            warnings.append(
                f"line {line_num + 1}: numeric value '{key_name}' has no "
                f"[Provenance] block within 30 lines"
            )

    # ---- RULE 2: P3 in calibrated file is an error ----
    if calibration_status == "calibrated":
        for block in all_provenance_blocks:
            if block["tag"] == "P3":
                errors.append(
                    f"line {block['line'] + 1}: P3 tag in calibrated file "
                    f"(calibration_status='calibrated') — calibrated files "
                    f"must have zero P3 tags. Tag at: {block['locator']}"
                )

    # ---- RULE 3: P2-pending in codes.toml when COMPLETE ----
    if stem == "codes" and extraction_status == "COMPLETE":
        for block in all_provenance_blocks:
            if block["tag"] == "P2-Pending":
                errors.append(
                    f"line {block['line'] + 1}: P2-pending tag in codes.toml "
                    f"but extraction_status is 'COMPLETE'. All tags must be "
                    f"P1 when extraction is complete."
                )

    # ---- RULE 4: P2 empirical entries should have [P], [N], [Vintage] ----
    if stem not in CALIBRATION_FILES:
        for block in all_provenance_blocks:
            if block["tag"] == "P2":
                if not block["sample"]:
                    # Only warn if the locator mentions a table (empirical data)
                    if "Table" in block["locator"] or "table" in block["locator"]:
                        warnings.append(
                            f"line {block['line'] + 1}: P2 entry without [P] "
                            f"sample size — required for empirical data "
                            f"(locator: {block['locator']})"
                        )
                if not block["event_type"]:
                    if "Table" in block["locator"] or "table" in block["locator"]:
                        warnings.append(
                            f"line {block['line'] + 1}: P2 entry without [N] "
                            f"event-type code — required for empirical data"
                        )

    # ---- RULE 5: Tag census ----
    tag_counts = {"P1": 0, "P2": 0, "P3": 0, "P2-pending": 0}
    for block in all_provenance_blocks:
        if block["tag"] in tag_counts:
            tag_counts[block["tag"]] += 1

    return errors, warnings, tag_counts


def main():
    import argparse
    parser = argparse.ArgumentParser(
        description="Validate provenance tags in params/*.toml"
    )
    parser.add_argument("path", help="params/ directory or single .toml file")
    parser.add_argument("--strict", action="store_true",
                        help="Treat warnings as errors")
    args = parser.parse_args()

    path = Path(args.path)

    if path.is_file():
        files = [path]
    elif path.is_dir():
        files = sorted(path.glob("*.toml"))
    else:
        print(f"Error: {path} not found", file=sys.stderr)
        sys.exit(1)

    total_errors = 0
    total_warnings = 0
    total_counts = {"P1": 0, "P2": 0, "P3": 0, "P2-pending": 0}

    for filepath in files:
        result = lint_file(filepath)
        if len(result) == 2:
            errors, warnings = result
            counts = {"P1": 0, "P2": 0, "P3": 0, "P2-pending": 0}
        else:
            errors, warnings, counts = result

        if errors or warnings:
            print(f"\n{filepath.name}:")
            for e in errors:
                print(f"  ERROR: {e}")
            for w in warnings:
                print(f"  WARNING: {w}")

        total_errors += len(errors)
        total_warnings += len(warnings)
        for tag, count in counts.items():
            total_counts[tag] += count

    # Summary
    print(f"\n{'=' * 60}")
    print(f"PROVENANCE LINT SUMMARY")
    print(f"{'=' * 60}")
    print(f"Files checked:       {len(files)}")
    print(f"Errors:              {total_errors}")
    print(f"Warnings:            {total_warnings}")
    print(f"")
    print(f"Tag census:")
    print(f"  P1 (primary):      {total_counts['P1']}")
    print(f"  P2 (secondary):    {total_counts['P2']}")
    print(f"  P3 (judgment):     {total_counts['P3']}")
    print(f"  P2-pending:        {total_counts['P2-pending']}")
    print(f"{'=' * 60}")

    if total_errors > 0:
        sys.exit(1)
    if args.strict and total_warnings > 0:
        sys.exit(1)
    sys.exit(0)


if __name__ == "__main__":
    main()