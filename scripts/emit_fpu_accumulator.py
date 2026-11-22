#!/usr/bin/env python3
"""Extract reviewed EE Add/Sub/MAC numeric columns; never use a numeric model."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import tomllib

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "tests/fixtures/fpu-accumulator-observations.json"
OPS = (("madd", "FAFF"), ("madda", "AAFF"), ("msub", "FAFF"), ("msuba", "AAFF"),
       ("add", "FFF"), ("adda", "AFF"), ("sub", "FFF"), ("suba", "AFF"))


def checked(directory, files):
    texts = {}
    for name, identity in files.items():
        data = (directory / name).read_bytes()
        if (hashlib.sha256(data).hexdigest() != identity["sha256"]
                or len(data) != identity["bytes"]):
            raise ValueError("Arithmetic reference identity changed: " + name)
        texts[name] = data.decode()
    return texts


def extract(muldiv_dir, arithmetic_dir):
    pins = tomllib.loads((ROOT / "third_party/pins.toml").read_text())["reference"]
    pin = next(p for p in pins if p["name"] == "ps2autotests-ee-div")
    muldiv_files = {Path(pin[kind]).name: {
        "path": pin[kind], "sha256": pin[kind + "_sha256"],
        "bytes": (muldiv_dir / Path(pin[kind]).name).stat().st_size}
        for kind in ("source", "inputs", "expected")}
    # Hashes are authoritative; pinned lengths are also available for these sources.
    for kind in ("source", "inputs", "expected"):
        if kind + "_bytes" in pin:
            muldiv_files[Path(pin[kind]).name]["bytes"] = pin[kind + "_bytes"]
    prior = json.loads((ROOT / "tests/fixtures/fpu-minmax-reference.json").read_text())["provenance"]
    if prior["commit"] != pin["commit"] or prior["license"] != pin["license"]:
        raise ValueError("Arithmetic tables must use the same reviewed revision")
    arithmetic_files = {name: {"path": m["path"], "sha256": m["SHA256"], "bytes": m["bytes"]}
                        for name, m in prior["source_files"].items()}
    muldiv = checked(muldiv_dir, muldiv_files)
    arithmetic = checked(arithmetic_dir, arithmetic_files)
    if muldiv["shared.h"] != arithmetic["shared.h"]:
        raise ValueError("Arithmetic operand definitions differ")
    constants = {n: int(v, 16) for n, v in re.findall(
        r"\b(CF_\w+)\[\d+\]\s*=\s*\{0x([0-9a-fA-F]+)\}", muldiv["shared.h"])}
    if len(constants) != 11:
        raise ValueError("Arithmetic input constants changed")

    def operand(token):
        token = token.split("/")[0]
        return constants[token] if token in constants else int(token, 16)

    records = []
    for op, macro in OPS:
        table = muldiv if op.startswith("m") else arithmetic
        source_name = "muldiv" if op.startswith("m") else "arithmetic"
        marker = "#define TEST_" + macro + "_FUNC(OP)"
        if table[source_name + ".cpp"].count(marker) != 1:
            raise ValueError("Arithmetic source macro is not unique")
        body = table[source_name + ".cpp"].split(marker, 1)[1]
        body = body.split("\n#define ", 1)[0].split("\nTEST_", 1)[0]
        count = len(re.findall(macro + r"_OP_DO_[IM]+\(OP,", body))
        rows = []
        for number, line in enumerate(table[source_name + ".expected"].splitlines(), 1):
            if not line.startswith("  " + op + " "):
                continue
            left, result = line.split(": ", 1)
            expected = int(result[:8], 16)
            if source_name == "muldiv":
                match = re.fullmatch(r"  " + op + r" \(([^)]+)\) ([^,]+), (.+)", left)
                if not match:
                    raise ValueError("Unrecognized MAC operand columns")
                acc, fs, ft = (operand(v) for v in match.groups())
                if op in ("madd", "msub"):
                    observed = re.search(r" \(([0-9a-f]{8})/[^)]*\)$", result)
                    if not observed:
                        raise ValueError("MAC accumulator readback is missing")
                    observed_acc = int(observed[1], 16)
                else:
                    observed_acc = expected
            else:
                match = re.fullmatch(r"  " + op + r" ([^,]+), (.+)", left)
                if not match:
                    raise ValueError("Unrecognized Add/Sub operand columns")
                fs, ft = (operand(v) for v in match.groups())
                acc = 0x3E800000
                observed_acc = expected if op.endswith("a") else acc
            rows.append({"op": op, "acc": acc, "fs": fs, "ft": ft,
                         "expected": expected, "observed_acc": observed_acc,
                         "source_file": source_name + ".expected", "source_line": number})
        if len(rows) != count or count != (59 if source_name == "muldiv" else 36):
            raise ValueError("Arithmetic columns differ from the original macro")
        records.extend(rows)
    if len(records) != 380:
        raise ValueError("Arithmetic published row count changed")
    return {
        "format": 1,
        "provenance": {
            "kind": "published-third-party-console-numeric-observations",
            "repository": "unknownbrackets/ps2autotests", "commit": pin["commit"],
            "license": "ISC", "notice": "licenses/ps2autotests-ISC.txt",
            "sources": {**muldiv_files, **arithmetic_files},
            "numeric_model_used_for_expectations": False,
            "physical_execution_of_our_fixture": False,
            "method": "Literal raw result columns, named operands resolved from reviewed shared.h. MAC FPR variants retain the separately printed ACC; ACC-writing variants are read with the original MADD(-0,+0).",
            "own_contracts": ["Add/Sub initial ACC preservation at0.25", "Aliases, seeded FCR preservation and canaries", "Repeated readback of an ACC result is not an additional hardware observation"],
            "limits": ["380 numeric rows, including duplicates; no arithmetic FCR31 or timing observation.", "History, context and snapshot controls are separate own contracts."]},
        "observations": records,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--muldiv-dir", required=True, type=Path)
    parser.add_argument("--arithmetic-dir", required=True, type=Path)
    parser.add_argument("--output", type=Path, help="Create a review candidate; existing files are refused")
    args = parser.parse_args()
    data = (json.dumps(extract(args.muldiv_dir, args.arithmetic_dir), indent=2) + "\n").encode()
    if args.output:
        with args.output.open("xb") as out:
            out.write(data)
    elif OUTPUT.read_bytes() != data:
        raise ValueError("Arithmetic observations differ from the reviewed columns")
    print(json.dumps({"published_records": 380, "sha256": hashlib.sha256(data).hexdigest()}))


if __name__ == "__main__":
    main()
