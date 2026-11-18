"""Scope, corruption and negative controls for the M5 capture comparator."""
from dataclasses import replace
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from ee_pc_capture import Capture, PACKET, RAM_BYTES, compare
from ee_pc_fixture import fixture


class EePcCaptureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.zero = bytes(RAM_BYTES)
        cls.capture = Capture(0x100140, 0x100000, 0, 79, 1,
                              tuple(range(171)), cls.zero)

    def test_raw_metadata_is_preserved_separately(self):
        other = replace(self.capture, raw_context_pc=0x100140, frame=9,
                        cycle=44427739, hit=7)
        result = compare(self.capture, other, [(0x100000, 0x4000)])
        self.assertTrue(result['equal'])
        self.assertEqual(result['left_metadata']['cycle'], 79)
        self.assertEqual(result['right_metadata']['cycle'], 44427739)
        self.assertEqual(result['left_metadata']['raw_context_pc'], 0x100000)
        self.assertNotEqual(result['left_metadata'], result['right_metadata'])

    def test_same_registers_at_wrong_semantic_pc_are_rejected(self):
        result = compare(self.capture, replace(self.capture, site_pc=0x100144),
                         [(0x100000, 0x4000)])
        self.assertFalse(result['same_site'])
        self.assertFalse(result['equal'])

    def test_upper_lanes_and_special_registers_are_checked(self):
        for index, name in ((71, 'GPR[17].w[3]'), (130, 'HI.w[2]'),
                            (135, 'LO.w[3]'), (136, 'SA'), (168, 'FPR[31]'),
                            (169, 'FACC'), (170, 'FCR31')):
            with self.subTest(name=name):
                words = list(self.capture.words)
                words[index] ^= 0xffffffff
                result = compare(self.capture, replace(self.capture, words=tuple(words)),
                                 [(0x100000, 0x4000)])
                self.assertFalse(result['equal'])
                self.assertEqual(result['different_registers'], [name])

    def test_ram_scope_is_explicit_and_default_is_complete(self):
        ram = bytearray(self.zero)
        ram[0x102004:0x102008] = b'ABCD'
        ram[0x200000] = 1
        other = replace(self.capture, ram=bytes(ram))
        scoped = compare(self.capture, other, [(0x100000, 0x4000)])
        complete = compare(self.capture, other)
        self.assertEqual(scoped['RAM_ranges'][0]['different_bytes'], 4)
        self.assertEqual(complete['RAM_ranges'][0]['different_bytes'], 5)
        self.assertEqual(complete['RAM_ranges'][0]['bytes'], RAM_BYTES)
        self.assertFalse(scoped['equal'])
        self.assertFalse(complete['equal'])
        outside = compare(self.capture, other, [(0, 0x100000)])
        self.assertTrue(outside['equal'])
        self.assertEqual(outside['RAM_ranges'][0]['bytes'], 0x100000)

    def test_invalid_ram_ranges_do_not_silently_reduce_scope(self):
        for ranges in ([], [(-1, 4)], [(0, 0)], [(RAM_BYTES, 1)],
                       [(0, 8), (4, 8)]):
            with self.subTest(ranges=ranges), self.assertRaises(ValueError):
                compare(self.capture, self.capture, ranges)

    def test_packet_parser_preserves_little_endian_64_bit_metadata(self):
        with tempfile.TemporaryDirectory(prefix='ee-pc-own-') as temporary:
            directory = Path(temporary)
            raw = PACKET.pack(b'EEPCAP1\0', 1, 0x100140, 0x100000,
                              0x1020304050607080, 0xfedcba9876543210, 7,
                              *range(171))
            self.assertEqual(len(raw), 728)
            (directory / 'ee-pc.bin').write_bytes(raw)
            with (directory / 'ee-memory.bin').open('wb') as stream:
                stream.truncate(RAM_BYTES)
            capture = Capture.read(directory)
            self.assertEqual(capture.frame, 0x1020304050607080)
            self.assertEqual(capture.cycle, 0xfedcba9876543210)
            self.assertEqual(capture.words[170], 170)
            self.assertEqual(capture.ram, self.zero)

    def test_corrupt_or_incomplete_capture_is_rejected(self):
        with tempfile.TemporaryDirectory(prefix='ee-pc-own-') as temporary:
            directory = Path(temporary)
            raw = PACKET.pack(b'EEPCAP1\0', 1, 0x100140, 0x100000, 0, 79, 1,
                              *range(171))
            with (directory / 'ee-memory.bin').open('wb') as stream:
                stream.truncate(RAM_BYTES)
            for damaged in (raw[:-1], raw + b'X', b'BADMAGIC' + raw[8:]):
                (directory / 'ee-pc.bin').write_bytes(damaged)
                with self.assertRaises(ValueError):
                    Capture.read(directory)
            for offset, value in ((8, 2), (12, 0x100141), (36, 0)):
                damaged = bytearray(raw)
                struct.pack_into('<I', damaged, offset, value)
                (directory / 'ee-pc.bin').write_bytes(damaged)
                with self.assertRaises(ValueError):
                    Capture.read(directory)
            (directory / 'ee-pc.bin').write_bytes(raw)
            (directory / 'ee-memory.bin').write_bytes(b'partial RAM')
            with self.assertRaises(ValueError):
                Capture.read(directory)
            (directory / 'ee-memory.bin').unlink()
            with self.assertRaises(FileNotFoundError):
                Capture.read(directory)

    def test_own_fixture_identity_and_store_boundary(self):
        elf, layout = fixture()
        frozen = json.loads((ROOT / 'tests/fixtures/ee-pc-reference.json').read_text())
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen['ELF_sha256'])
        self.assertEqual(layout['post_store_pc'] - layout['pre_store_pc'], 4)
        self.assertEqual(layout['owned_range'], [0x100000, 0x4000])
        self.assertEqual(frozen['capture_header_sha256'], hashlib.sha256(
            (ROOT / 'tests/ee_pc_capture.hpp').read_bytes()).hexdigest())
        self.assertEqual(frozen['points']['pre']['architectural_words'], 171)
        self.assertNotEqual(frozen['points']['pre']['owned_RAM_sha256'],
                            frozen['points']['post']['owned_RAM_sha256'])
