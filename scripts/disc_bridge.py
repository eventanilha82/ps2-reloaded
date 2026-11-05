#!/usr/bin/env python3
"""Bounded metadata adapter around the pinned upstream ISO9660 reader.

Only reads. Extraction and compilation remain in the upstream port pipeline.
"""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import struct
import sys

sys.dont_write_bytecode = True
SECTOR = 2048


def inspect(upstream, source):
    module_path = upstream / "scripts/disc.py"
    spec = importlib.util.spec_from_file_location("ps2_upstream_disc", module_path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)

    class CheckedImage(module.Image):
        def __init__(self, path):
            self.visited = set()
            super().__init__(path)

        def read(self, sector, count):
            if sector < 0 or count < 0 or count > 32768 or (sector + count) * SECTOR > self.size:
                raise ValueError("ISO extent is outside the image or exceeds the metadata limit")
            data = super().read(sector, count)
            if len(data) != count * SECTOR:
                raise ValueError("Truncated ISO extent")
            return data

        def walk(self, layer, lba, size, prefix):
            key = (layer.index, lba, size)
            if key in self.visited or prefix.count("/") > 32:
                raise ValueError("Cyclic or excessively deep ISO directory")
            if size <= 0 or size > 64 * 1024 * 1024:
                raise ValueError("Invalid ISO directory size")
            self.visited.add(key)
            yield from super().walk(layer, lba, size, prefix)

        def find(self, path):
            self.visited.clear()
            return super().find(path)

    if not source.is_file() or source.stat().st_size < 18 * SECTOR:
        raise ValueError("Image is too short for ISO9660")
    if source.stat().st_size % SECTOR:
        raise ValueError("Expected a cooked ISO with 2048-byte sectors")
    with source.open("rb") as file:
        file.seek(16 * SECTOR)
        pvd = file.read(SECTOR)
    if pvd[:7] != b"\x01CD001\x01" or struct.unpack_from("<H", pvd, 128)[0] != SECTOR:
        raise ValueError("Not an ISO9660 image with 2048-byte sectors")
    sectors = struct.unpack_from("<I", pvd, 80)[0]
    if sectors == 0 or sectors * SECTOR > source.stat().st_size:
        raise ValueError("ISO volume is truncated")
    image = CheckedImage(str(source))
    try:
        def read_file(name, limit):
            entry = image.find(name)
            if entry is None:
                raise ValueError(f"Missing {name} in the disc image")
            _, _, sector, size = entry
            if size <= 0 or size > limit or sector * SECTOR + size > image.size:
                raise ValueError(f"Invalid or truncated extent for {name}")
            image.file.seek(sector * SECTOR)
            data = image.file.read(size)
            if len(data) != size:
                raise ValueError(f"Truncated {name}")
            return data

        cnf = read_file("SYSTEM.CNF", 65536).decode("ascii", "strict")
        match = re.search(r"^\s*BOOT2\s*=\s*cdrom0?:[\\/]+([^\r\n;]+)(?:;1)?\s*$", cnf, re.I | re.M)
        if not match:
            raise ValueError("SYSTEM.CNF has no valid BOOT2 entry")
        boot = match.group(1).strip().upper()
        # The upstream pipeline expects a root boot executable. Refuse paths
        # its extraction script could interpret as directory traversal.
        if not re.fullmatch(r"[A-Z0-9_-]+\.[A-Z0-9]+", boot):
            raise ValueError("Unsupported boot path; expected a root executable")
        elf = read_file(boot, 32 * 1024 * 1024)
        if len(elf) < 52 or elf[:7] != b"\x7fELF\x01\x01\x01" or struct.unpack_from("<H", elf, 18)[0] != 8:
            raise ValueError("Boot executable is not a little-endian ELF32 MIPS program")
        entry, phoff = struct.unpack_from("<II", elf, 24)
        phsize, phnum = struct.unpack_from("<HH", elf, 42)
        if phsize != 32 or phnum == 0 or phoff + phsize * phnum > len(elf):
            raise ValueError("Invalid ELF program header table")
        executable_entry = False
        for index in range(phnum):
            kind, offset, vaddr, _, filesz, memsz, flags, _ = struct.unpack_from("<8I", elf, phoff + index * 32)
            if kind != 1:
                continue
            address = vaddr & 0x1FFFFFFF
            if filesz > memsz or offset + filesz > len(elf) or address + memsz > 32 * 1024 * 1024:
                raise ValueError("ELF load segment is outside the file or EE RAM")
            if flags & 1 and vaddr <= entry < vaddr + filesz:
                executable_entry = True
        if not executable_entry or entry % 4:
            raise ValueError("ELF entry is not aligned executable code")
        return {"volume": image.layers[0].volume, "boot": match.group(0).strip(), "boot_id": boot,
                "elf_sha256": hashlib.sha256(elf).hexdigest(), "elf_entry": entry, "layers": len(image.layers)}
    finally:
        image.file.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upstream", type=Path, required=True)
    parser.add_argument("iso", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(inspect(args.upstream, args.iso)))
    except (OSError, ValueError, IndexError, RecursionError, struct.error, UnicodeError) as error:
        print(f"ISO inspection failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

