#!/usr/bin/env python3
"""Extract MUL/MULA numeric observations from reviewed, pinned test data."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import tomllib

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "tests/fixtures/fpu-mul-observations.json"


def extract(directory):
    pins = tomllib.loads((ROOT / "third_party/pins.toml").read_text())["reference"]
    pin = next(p for p in pins if p["name"] == "ps2autotests-ee-div")
    texts, sources = {}, []
    for kind in ("source", "inputs", "expected"):
        path = pin[kind]
        data = (directory / Path(path).name).read_bytes()
        if hashlib.sha256(data).hexdigest() != pin[kind + "_sha256"]:
            raise ValueError("MUL reference identity changed; review the source first")
        texts[kind] = data.decode()
        sources.append({"path": path, "sha256": pin[kind + "_sha256"]})
    constants = {name: int(value, 16) for name, value in re.findall(
        r"(CF_\w+)\[\d+\] = \{0x([0-9A-Fa-f]+)\}", texts["inputs"])}
    if len(constants) != 11:
        raise ValueError("MUL input constants changed")

    def operand(token):
        token = token.split("/")[0]
        return constants[token] if token.startswith("CF_") else int(token, 16)

    observations = []
    for op, macro in (("mul", "FFF"), ("mula", "AFF")):
        marker = "#define TEST_" + macro + "_FUNC(OP)"
        if texts["source"].count(marker) != 1:
            raise ValueError("MUL source macro is not unique")
        body = texts["source"].split(marker, 1)[1].split("\n#define ", 1)[0]
        body = body.split("\nTEST_FFF_FUNC(", 1)[0]
        count = len(re.findall(macro + r"_OP_DO_[IM]+\(OP,", body))
        rows = []
        for number, line in enumerate(texts["expected"].splitlines(), 1):
            match = re.fullmatch(r"  " + op + r" ([^,]+), ([^:]+): ([0-9a-f]{8})/[^\n]+", line)
            if match:
                fs, ft, result = match.groups()
                rows.append({"op": op, "fs": operand(fs), "ft": operand(ft),
                             "expected": int(result, 16), "source_line": number})
        if len(rows) != count or count != 36:
            raise ValueError("MUL published rows differ from the original macro")
        observations.extend(rows)
    return {
        "format": 1,
        "provenance": {
            "kind": "published-third-party-console-observations",
            "source_reference": pin["name"],
            "url": pin["url"], "commit": pin["commit"],
            "license": pin["license"], "notice": "licenses/ps2autotests-ISC.txt",
            "sources": sources,
            "method": "Literal result columns; named operands resolved from pinned shared.h. MULA is observed with the original MADD(-0,+0) ACC readout.",
            "numeric_model_used_for_expectations": False,
            "physical_execution_of_our_fixture": False,
            "limits": ["Finite published numeric results, not our own console captures.",
                       "No FCR31, hidden ACC overflow history, MAC/VU or timing qualification."]
        },
        "observations": observations,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, help="Create a review candidate; existing files are refused")
    args = parser.parse_args()
    data = (json.dumps(extract(args.source_dir), indent=2) + "\n").encode()
    if args.output:
        with args.output.open("xb") as output:
            output.write(data)
    elif OUTPUT.read_bytes() != data:
        raise ValueError("MUL observation fixture differs from the pinned columns")
    print(json.dumps({"published_records": 72, "sha256": hashlib.sha256(data).hexdigest()}))


if __name__ == "__main__":
    main()
