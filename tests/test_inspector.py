#!/usr/bin/env python3
"""Exercise executable orchestration and reporting end to end."""
import pathlib
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / 'build/ELFBinaryInspector'
sys.argv = sys.argv[:1]

class InspectorTests(unittest.TestCase):
    def test_complete_report(self):
        result = subprocess.run([str(EXE), 'sample.elf'], cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, (ROOT / 'tests/sample.expected').read_text())

    def test_malformed_file_reports_error_without_partial_output(self):
        data = bytearray((ROOT / 'sample.elf').read_bytes())
        data[0] = 0
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / 'invalid.elf'
            path.write_bytes(data)
            result = subprocess.run([str(EXE), str(path)], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertTrue(result.stderr.strip())
        self.assertEqual(result.stdout, '')

    def run_fixture(self, data):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / 'fixture.elf'
            path.write_bytes(data)
            return subprocess.run([str(EXE), str(path)], capture_output=True, text=True)

    def test_invalid_name_produces_no_partial_report(self):
        data = bytearray((ROOT / 'sample.elf').read_bytes())
        section_offset = struct.unpack_from('<Q', data, 40)[0]
        struct.pack_into('<I', data, section_offset + 64, 0xffffffff)
        result = self.run_fixture(data)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('section-name', result.stderr)
        self.assertEqual(result.stdout, '')

    def test_undefined_names_and_empty_program_table(self):
        data = bytearray((ROOT / 'sample.elf').read_bytes())
        struct.pack_into('<H', data, 62, 0)  # SHN_UNDEF
        struct.pack_into('<H', data, 56, 0)  # program header count
        struct.pack_into('<H', data, 54, 0)  # program header entry size
        result = self.run_fixture(data)
        self.assertEqual(result.returncode, 0, result.stderr)
        sections = result.stdout.split('Sections\n', 1)[1].split('\n\nProgram headers', 1)[0].splitlines()[1:]
        self.assertEqual(len(sections), 14)
        for index, row in enumerate(sections):
            self.assertEqual(len(row.split()), 3)
            self.assertEqual(int(row.split()[0]), index)
        self.assertNotIn('.interp', result.stdout)
        program_rows = result.stdout.split('\nProgram headers\n', 1)[1].splitlines()
        self.assertEqual(len(program_rows), 1)  # heading only

    def test_missing_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / 'missing.elf'
            result = subprocess.run([str(EXE), str(path)], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(result.stdout, '')
        self.assertTrue(result.stderr.strip())

if __name__ == '__main__': unittest.main(verbosity=2)
