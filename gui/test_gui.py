import os
from pathlib import Path
import subprocess
import tempfile
import time
import tkinter as tk
import unittest
from unittest.mock import patch

from files_gui import COLLISION, Job, Window


class FilesTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.src = self.folder / "příliš žlutý.bin"
        self.src.write_bytes(bytes(range(256)))
        self.dest = self.folder / "nový soubor.enc"
        self.password = "žluť oučký"

    def test_roundtrip(self):
        for size in (0, 1, 15, 16, 17, 256):
            with self.subTest(size=size):
                payload = bytes(range(size))
                self.src.write_bytes(payload)
                Job("encrypt", self.src, self.dest, self.password).finish()
                restored = self.dest.with_suffix(".out")
                Job("decrypt", self.dest, restored, self.password).finish()
                self.assertEqual(restored.read_bytes(), payload)
                self.assertEqual(restored.stat().st_mode & 0o777, 0o600)
                self.assertEqual(self.src.read_bytes(), payload)
                restored.unlink()
                self.dest.unlink()

    def test_bad_padding(self):
        # First encrypted block decrypts to 16 zero bytes: invalid final padding.
        self.src.write_bytes(bytes(16))
        Job("encrypt", self.src, self.dest, self.password).finish()
        self.src.write_bytes(self.dest.read_bytes()[:16])
        self.dest.unlink()
        with self.assertRaises(ValueError):
            Job("decrypt", self.src, self.dest, self.password).finish()
        self.assertFalse(self.dest.exists())

    def test_collisions(self):
        original = self.src.read_bytes()
        for link in (lambda: self.dest.write_bytes(b"keep"),
                     lambda: self.dest.symlink_to("missing"),
                     lambda: os.link(self.src, self.dest)):
            link()
            with self.assertRaisesRegex(ValueError, COLLISION):
                Job("encrypt", self.src, self.dest, self.password)
            self.dest.unlink()
        job = Job("encrypt", self.src, self.dest, self.password)
        self.dest.write_bytes(b"keep")
        with self.assertRaisesRegex(ValueError, COLLISION):
            job.finish()
        self.assertEqual(self.dest.read_bytes(), b"keep")
        self.assertEqual(self.src.read_bytes(), original)

    def test_validation(self):
        for password in ("", "ž" * 17, "a\0b"):
            with self.assertRaises(ValueError):
                Job("encrypt", self.src, self.dest, password)
        with self.assertRaises(ValueError):
            Job("encrypt", self.folder, self.dest, self.password)
        with self.assertRaises(FileNotFoundError):
            Job("encrypt", self.dest, self.dest, self.password)

    def test_directory_syntax(self):
        for suffix in ("/", "/.", "/.."):
            with self.assertRaisesRegex(ValueError, "názvem"):
                Job("encrypt", self.src, str(self.dest) + suffix, self.password)
        self.assertFalse(self.dest.exists())

    def test_missing_worker(self):
        with patch("files_gui.WORKER", self.folder / "missing"):
            with self.assertRaisesRegex(ValueError, "make -B gui/worker"):
                Job("encrypt", self.src, self.dest, self.password)
        self.assertFalse(self.dest.exists())

    def test_cancel_during_worker_sync(self):
        # Link a test-only fsync stand-in that stops at the exact sync boundary.
        source = Path(__file__).resolve().parent.parent
        shim = self.folder / "sync.cpp"
        shim.write_text('#include <csignal>\nextern "C" int __wrap_fsync(int) '
                        '{ raise(SIGSTOP); return -1; }\n')
        worker = self.folder / "worker"
        subprocess.run(["g++", "gui/worker.cpp", "clsCrypto.cpp",
                        "Encryptions/Encryptions/AES.cpp", "Encryptions/Encryptions/SymAlg.cpp",
                        *sorted(Path(source, "Encryptions/common").glob("*.cpp")),
                        shim, "-Wl,--wrap=fsync", "-o", worker], cwd=source, check=True)
        with patch("files_gui.WORKER", worker):
            job = Job("encrypt", self.src, self.dest, self.password)
        try:
            deadline = time.monotonic() + 5
            while not os.waitid(os.P_PID, job.process.pid, os.WSTOPPED | os.WNOHANG):
                self.assertLess(time.monotonic(), deadline, "worker did not enter fsync")
                time.sleep(.01)
            self.assertFalse(self.dest.exists())
        finally:
            job.cancel()
        self.assertLess(job.process.wait(timeout=5), 0)
        self.assertFalse(self.dest.exists())
        self.assertEqual(self.src.read_bytes(), bytes(range(256)))

    @unittest.skipUnless(os.environ.get("DISPLAY"), "requires X11 display")
    def test_window(self):
        root = tk.Tk()
        app = Window(root)
        self.addCleanup(lambda: app.close() if not closed else None)
        closed = False
        root.update()
        self.assertTrue(root.winfo_ismapped())
        app.controls[1].invoke()
        self.assertTrue(app.fields["confirm"].instate(["disabled"]))
        app.controls[0].invoke()
        with patch("files_gui.filedialog.askopenfilename", return_value=str(self.src)), \
             patch("files_gui.filedialog.asksaveasfilename", return_value=str(self.dest)):
            app.controls[3].invoke()
            app.controls[5].invoke()
        app.fields["source"].focus_force()
        root.update()
        root.event_generate("<Tab>")
        root.update()
        self.assertNotEqual(root.focus_get(), app.fields["source"])
        for key in ("password", "confirm"):
            self.assertTrue(app.fields[key].cget("show"))
            app.fields[key].insert(0, self.password)
        app.run.invoke()
        deadline = time.monotonic() + 5
        while app.job and time.monotonic() < deadline:
            root.update()
            time.sleep(.01)
        self.assertEqual(app.status.get(), "Uloženo: " + str(self.dest))
        self.assertFalse(app.fields["password"].get())
        self.dest.unlink()
        for action in ("escape", "close"):
            for key in ("password", "confirm"):
                app.fields[key].insert(0, self.password)
            app.run.invoke()
            self.assertIsNotNone(app.job)
            if action == "escape":
                root.event_generate("<Escape>")
                root.update()
                self.assertIsNone(app.job)
            else:
                app.close()
                closed = True
            self.assertFalse(self.dest.exists())
        self.assertEqual(list(self.folder.iterdir()), [self.src])


if __name__ == "__main__":
    unittest.main()
