#!/usr/bin/env python3
"""Extract published console columns from two reviewed, pinned source files."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import tomllib

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "tests/fixtures/fpu-divunit-observations.json"


def extract(directory):
    pins = tomllib.loads((ROOT / "third_party/pins.toml").read_text())["reference"]
    selected = [next(p for p in pins if p["name"] == name) for name in
                ("yaps2-ee-divunit-console", "yaps2-ee-divunit-witnesses")]
    texts, sources = [], []
    for pin in selected:
        data = (directory / Path(pin["source"]).name).read_bytes()
        if len(data) != pin["source_bytes"] or hashlib.sha256(data).hexdigest() != pin["source_sha256"]:
            raise ValueError("Console source identity changed; review the reference before updating")
        texts.append(data.decode())
        sources.append({key: pin[key] for key in
                        ("name", "url", "commit", "source", "source_sha256", "source_bytes", "license")})

    def table(text, kind, name, count):
        marker = f"constexpr {kind} {name}[] = {{"
        if text.count(marker) != 1:
            raise ValueError("Console table is not unique")
        rows = re.findall(r"\{([^{}]+)\}", text.split(marker, 1)[1].split("};", 1)[0])
        if len(rows) != count:
            raise ValueError("Console row count changed")
        return rows

    def words(row, count):
        values = re.findall(r"0x([0-9A-Fa-f]+)u", row)
        if len(values) != count:
            raise ValueError("Console column count changed")
        return [f"{int(value, 16):08X}" for value in values]

    console = []
    for row in table(texts[0], "ConsoleRow", "kRows", 87):
        fs, ft, sqrt, div, rsqrt, *_ = words(row, 8)
        console.append([fs, ft, sqrt, div, rsqrt])
    witnesses = []
    for row in table(texts[1], "DivRow", "kRows", 21):
        fs, ft, div, _ieee_div, sqrt, _ieee_sqrt, rsqrt, two_step = words(row, 8)
        witnesses.append([fs, ft, div, sqrt, rsqrt, two_step])
    laws = []
    for row in table(texts[1], "LawRow", "kLawRows", 14):
        kind = row.strip().split(",", 1)[0]
        if kind not in ("LAW_DIV_FIRES", "LAW_SQRT_FIRES", "LAW_SQRT_TIGHT", "LAW_SQRT_SILENT"):
            raise ValueError("Unknown console witness kind")
        fs, ft, result, _ieee = words(row, 4)
        laws.append(["div" if kind == "LAW_DIV_FIRES" else "sqrt", fs, ft, result])
    return {
        "schema": 1,
        "license": "GPL-3.0-or-later",
        "notice": "licenses/yaps2-divunit-NOTICE.txt",
        "provenance": {
            "kind": "published-third-party-console-observations",
            "copyright": "2026 yaps2 Dev Team",
            "hardware": "SCPH-90000",
            "witness_FCR0": "00002E40",
            "sources": sources,
            "numeric_model_used_for_expectations": False,
            "method": "Select only con_* columns and the individually remeasured LawRow console column; exclude ieee_* and software-derived expectations.",
            "limits": [
                "Published captures, not our own physical-console measurements; the full raw capture archive is not included.",
                "These are selected witnesses, not the exhaustive corpus described by the authors.",
                "Repeated operands retain their distinct table provenance; they are not additional independent measurements.",
                "Our EE transport is a separate program and does not reproduce capture timing or certify FCR31."
            ]
        },
        "columns": {
            "console": ["fs", "ft", "sqrt", "div", "rsqrt"],
            "witnesses": ["fs", "ft", "div", "sqrt", "rsqrt", "two_step"],
            "laws": ["op", "fs", "ft", "result"]
        },
        "observations": {"console": console, "witnesses": witnesses, "laws": laws}
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, help="Write a new review candidate; existing files are refused")
    args = parser.parse_args()
    value = extract(args.source_dir)
    data = (json.dumps(value, indent=2) + "\n").encode()
    if args.output:
        with args.output.open("xb") as output:
            output.write(data)
    elif OUTPUT.read_bytes() != data:
        raise ValueError("Published observation fixture differs from the pinned source columns")
    print(json.dumps({"console_rows": 87, "witness_rows": 21, "law_rows": 14,
                      "sha256": hashlib.sha256(data).hexdigest()}))


if __name__ == "__main__":
    main()
