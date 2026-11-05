"""Publication regression cases use original synthetic paths and bytes."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("repo_check", ROOT / "scripts/repo_check.py")
CHECK = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECK)


class PublicationTests(unittest.TestCase):
    def test_source_and_public_placeholders_are_allowed(self):
        self.assertEqual(CHECK.publication_errors("docs/evidence/check.log", b"${PROJECT}/target; ${LOCAL_HOME}/tools"), [])

    def test_forced_private_files_are_rejected(self):
        for root in [".work", ".cache", ".tools", "target"]:
            self.assertTrue(CHECK.publication_errors(f"{root}/sample.txt", b"original synthetic fixture"))

    def test_game_extensions_and_generated_sources_are_rejected(self):
        for name in ["own.ISO", "own.elf", "card.ps2", "scene.state", "unit_0010.cpp"]:
            self.assertTrue(CHECK.publication_errors(name, b"original synthetic fixture"))

    def test_executable_cannot_be_renamed_to_text(self):
        self.assertTrue(CHECK.publication_errors("fixture.txt", b"\x7fELF" + bytes(20)))

    def test_personal_absolute_path_is_rejected(self):
        synthetic = "/" + "Users" + "/synthetic-owner/project/file"
        self.assertTrue(CHECK.publication_errors("evidence.json", synthetic.encode()))

    def test_dependency_checkout_is_not_vendored(self):
        self.assertTrue(CHECK.publication_errors("third_party/runtime/src.cpp", b"synthetic"))
        self.assertEqual(CHECK.publication_errors("third_party/pins.toml", b"# pinned inputs"), [])

    def test_unreviewed_binary_is_rejected(self):
        self.assertTrue(CHECK.publication_errors("unknown.dat", bytes([255, 254, 0])))


if __name__ == "__main__":
    unittest.main()
