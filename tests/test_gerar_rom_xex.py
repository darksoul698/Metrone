#!/usr/bin/env python3
"""Testes do gerador .xex-por-ROM: TitleID estavel, idempotencia, dry-run."""
import json, struct, subprocess, sys, tempfile, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "tools"))
from gerar_rom_xex import assign_title_id, clean_name, patch_title_id, read_title_id


def fake_xex(title_id=0x4D54524F):
    # XEX2 minimo: 1 optional header (execution info) + security info.
    security_offset = 0x30
    header_size = 0x400
    data = bytearray(header_size + 16)
    struct.pack_into(">4sIIIII", data, 0, b"XEX2", 1, header_size, 0,
                     security_offset, 1)
    exec_offset = 0x200
    struct.pack_into(">II", data, 0x18, 0x00040006, exec_offset)
    struct.pack_into(">IIIIBBBBI", data, exec_offset,
                     0, 0x10000001, 0, title_id, 0, 0, 1, 1, 0)
    return bytes(data)


class TestTitleId(unittest.TestCase):
    def test_stable_and_collision_free(self):
        table = {}
        a = assign_title_id("snes", "Super Mario World", table)
        self.assertEqual(a, assign_title_id("snes", "Super Mario World", table))
        self.assertEqual(a >> 16, 0x4D54)
        ids = {assign_title_id("snes", f"Jogo {i}", table) for i in range(300)}
        self.assertEqual(len(ids), 300)

    def test_clean_name(self):
        self.assertEqual(clean_name("Super Mario World (USA) [!]"),
                         "Super Mario World")

    def test_patch_roundtrip(self):
        patched = patch_title_id(fake_xex(), 0x4D54ABCD)
        self.assertEqual(read_title_id(patched), 0x4D54ABCD)


class TestGenerator(unittest.TestCase):
    def run_gen(self, tmp, *extra):
        return subprocess.run(
            [sys.executable, str(Path(__file__).parent.parent /
                                 "tools/gerar_rom_xex.py"),
             "--roms", str(tmp / "roms"), "--out", str(tmp / "Retro"),
             "--stub", str(tmp / "stub.xex"), *extra],
            capture_output=True, text=True)

    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        (self.tmp / "roms/snes").mkdir(parents=True)
        (self.tmp / "roms/snes/Jogo Teste (USA).sfc").write_bytes(b"rom")
        (self.tmp / "stub.xex").write_bytes(fake_xex())

    def test_dry_run_writes_nothing(self):
        r = self.run_gen(self.tmp, "--dry-run")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertFalse((self.tmp / "Retro").exists())

    def test_idempotent_and_preserves_edits(self):
        self.assertEqual(self.run_gen(self.tmp).returncode, 0)
        dest = self.tmp / "Retro/Super Nintendo/Jogo Teste"
        txt = (dest / "rom.txt").read_text()
        self.assertIn("titleid=4D54", txt)
        self.assertIn(r"rom=Usb0:\roms\snes\Jogo Teste (USA).sfc", txt)
        tid = read_title_id((dest / "default.xex").read_bytes())
        (dest / "rom.txt").write_text(txt.replace("ips=", "ips=traducao"))
        self.assertEqual(self.run_gen(self.tmp).returncode, 0)
        self.assertIn("ips=traducao", (dest / "rom.txt").read_text())
        self.assertEqual(tid, read_title_id((dest / "default.xex").read_bytes()))
        table = json.loads((self.tmp / "Retro/titleids.json").read_text())
        self.assertEqual(list(table.values()), [f"{tid:08X}"])


if __name__ == "__main__":
    unittest.main()
