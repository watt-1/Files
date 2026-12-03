import pathlib
import subprocess
import sys
import tempfile
import unittest

CLI = pathlib.Path(sys.argv.pop(1) if len(sys.argv) > 1 else "./main").resolve()


class PaddingTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.directory = pathlib.Path(temporary.name)

    def cli(self, decrypt, src, dest):
        return subprocess.run(
            [str(CLI)], input=f"{int(decrypt)}\n{src}\n{dest}\nsynthetic-pass\n",
            cwd=self.directory, text=True, capture_output=True, check=True,
        ).stdout

    def test_round_trips(self):
        for size in (0, 1, 2, 15, 16, 17, 31, 32, 33, 79, 256, 4097):
            with self.subTest(size=size):
                payload = bytes((i * 197 + 0x10) % 256 for i in range(size))
                (self.directory / "plain").write_bytes(payload)
                self.assertIn("úspěšně", self.cli(False, "plain", "encrypted"))
                self.assertEqual((self.directory / "encrypted").stat().st_size,
                                 (size // 16 + 1) * 16)
                self.assertIn("úspěšně", self.cli(True, "encrypted", "restored"))
                self.assertEqual((self.directory / "restored").read_bytes(), payload)

    def test_invalid_input_preserves_destination(self):
        (self.directory / "plain").write_bytes(b"synthetic file data")
        self.cli(False, "plain", "encrypted")
        valid = (self.directory / "encrypted").read_bytes()
        for invalid in (b"", valid[:-1]):
            with self.subTest(length=len(invalid)):
                (self.directory / "invalid").write_bytes(invalid)
                destination = self.directory / "restored"
                destination.write_bytes(b"keep")
                self.assertIn("Chyba", self.cli(True, "invalid", "restored"))
                self.assertEqual(destination.read_bytes(), b"keep")


if __name__ == "__main__":
    unittest.main()
