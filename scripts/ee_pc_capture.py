#!/usr/bin/env python3
"""Compare raw EEPCAP1 captures without rewriting clocks, PCs or memory.

Captures and reports containing game data belong in ignored .work/. A passing
comparison covers architectural registers and explicitly selected RAM ranges;
metadata is always reported separately and does not establish timing equality.
"""
import argparse
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import struct

RAM_BYTES = 32 << 20
PACKET = struct.Struct('<8sIIIQQQ171I')
REGISTER_NAMES = ([f'GPR[{i}].w[{j}]' for i in range(32) for j in range(4)]
                  + [f'HI.w[{j}]' for j in range(4)]
                  + [f'LO.w[{j}]' for j in range(4)] + ['SA']
                  + [f'FPR[{i}]' for i in range(32)] + ['FACC', 'FCR31'])


@dataclass(frozen=True)
class Capture:
    site_pc: int
    raw_context_pc: int
    frame: int
    cycle: int
    hit: int
    words: tuple
    ram: bytes

    @classmethod
    def read(cls, directory):
        directory = Path(directory)
        raw = (directory / 'ee-pc.bin').read_bytes()
        if len(raw) != PACKET.size:
            raise ValueError('EE capture must contain exactly 728 bytes')
        magic, version, site, context, frame, cycle, hit, *words = PACKET.unpack(raw)
        if magic != b'EEPCAP1\0' or version != 1 or site & 3 or not hit:
            raise ValueError('Unsupported or invalid EE capture header')
        memory = directory / 'ee-memory.bin'
        if memory.stat().st_size != RAM_BYTES:
            raise ValueError('EE capture must contain exactly 32 MiB of RAM')
        return cls(site, context, frame, cycle, hit, tuple(words), memory.read_bytes())

    def metadata(self):
        return {name: getattr(self, name) for name in
                ('site_pc', 'raw_context_pc', 'frame', 'cycle', 'hit')}


def compare(left, right, ranges=None):
    ranges = [(0, RAM_BYTES)] if ranges is None else list(ranges)
    if not ranges:
        raise ValueError('At least one RAM range is required')
    end = 0
    for start, size in sorted(ranges):
        if start < end or size <= 0 or start + size > RAM_BYTES:
            raise ValueError('RAM ranges must be positive, bounded and nonoverlapping')
        end = start + size
    changed = [name for name, a, b in zip(REGISTER_NAMES, left.words, right.words)
               if a != b]
    blocks = []
    for start, size in ranges:
        a, b = left.ram[start:start + size], right.ram[start:start + size]
        blocks.append({'start': start, 'bytes': size,
                       'different_bytes': sum(x != y for x, y in zip(a, b)),
                       'left_sha256': hashlib.sha256(a).hexdigest(),
                       'right_sha256': hashlib.sha256(b).hexdigest()})
    return {'format': 1, 'same_site': left.site_pc == right.site_pc,
            'left_metadata': left.metadata(), 'right_metadata': right.metadata(),
            'architectural_words': len(REGISTER_NAMES),
            'different_registers': changed, 'RAM_ranges': blocks,
            'equal': left.site_pc == right.site_pc and not changed
                     and not any(block['different_bytes'] for block in blocks),
            'scope': 'Architectural registers and specified RAM at the semantic PC; '
                     'raw metadata retained, no timing or whole-game acceptance'}


def ram_range(text):
    try:
        start, size = text.split(':')
        return int(start, 0), int(size, 0)
    except ValueError as error:
        raise argparse.ArgumentTypeError('Expected START:BYTES, e.g. 0x100000:0x4000') from error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('left', type=Path)
    parser.add_argument('right', type=Path)
    parser.add_argument('--ram-range', action='append', type=ram_range,
                        help='Explicit RAM scope; default compares all 32 MiB')
    parser.add_argument('--output', type=Path, help='Private JSON report; defaults to stdout')
    args = parser.parse_args()
    result = compare(Capture.read(args.left), Capture.read(args.right), args.ram_range)
    report = json.dumps(result, indent=2) + '\n'
    if args.output:
        with args.output.open('x') as stream:
            stream.write(report)
    else:
        print(report, end='')
    return 0 if result['equal'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
