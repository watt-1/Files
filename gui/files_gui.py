import os
import stat
import subprocess
import tkinter as tk
from threading import Thread
from contextlib import ExitStack
from pathlib import Path
from tkinter import filedialog, ttk

WORKER = Path(__file__).resolve().with_name("worker")
COLLISION = "Cíl již existuje. Zvolte nový název."
WARNING = ("Formát neověřuje správnost hesla ani neporušenost dat. "
           "I po úspěšném dešifrování může být obsah chybný.")


class Job:
    def __init__(self, mode, source, target, password):
        if mode not in ("encrypt", "decrypt") or not source or not target:
            raise ValueError("Vyberte vstupní soubor a nový cíl.")
        secret = password.encode("utf-8")
        if not 1 <= len(secret) <= 32 or b"\0" in secret:
            raise ValueError("Zadejte heslo o délce 1 až 32 bajtů v UTF-8.")
        if os.path.basename(os.fspath(target)) in ("", ".", ".."):
            raise ValueError("Cíl musí končit názvem nového souboru.")
        path = Path(target)
        self.name = path.name
        with ExitStack() as setup:
            def opened(path, flags, permissions=0o600, **kw):
                fd = os.open(path, flags, permissions, **kw)
                setup.callback(os.close, fd)
                return fd

            src = opened(source, os.O_RDONLY | os.O_NONBLOCK)
            if not stat.S_ISREG(os.fstat(src).st_mode):
                raise ValueError("Vstup musí být běžný soubor.")
            self.directory = opened(path.parent, os.O_RDONLY | os.O_DIRECTORY)
            try:
                os.stat(self.name, dir_fd=self.directory, follow_symlinks=False)
            except FileNotFoundError:
                pass
            else:
                raise ValueError(COLLISION)
            # No temporary pathname exists, even if either process terminates.
            self.output = opened(".", os.O_TMPFILE | os.O_RDWR, dir_fd=self.directory)
            try:
                self.process = subprocess.Popen(
                    [WORKER, mode, str(src), str(self.output)], stdin=subprocess.PIPE,
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                    pass_fds=(src, self.output))
            except FileNotFoundError as exc:
                raise ValueError("Chybí program gui/worker. V kořeni projektu spusťte make -B gui/worker.") from exc
            try:
                with self.process.stdin as pipe:
                    pipe.write(bytes([len(secret)]) + secret)
            except BaseException:
                self.process.kill()
                self.process.wait()
                raise
            self.resources = setup.pop_all()

    def finish(self):
        try:
            if self.process.wait() != 0:
                raise ValueError("Operace selhala. Zkontrolujte soubor, heslo a volné místo.")
            try:
                os.link(f"/proc/self/fd/{self.output}", self.name,
                        dst_dir_fd=self.directory, follow_symlinks=True)
            except FileExistsError:
                raise ValueError(COLLISION) from None
        finally:
            self.resources.close()

    def cancel(self):
        try:
            self.process.kill()
            # A worker blocked in kernel I/O may take time to exit.
            Thread(target=self.process.wait, daemon=True).start()
        finally:
            self.resources.close()


class Window:
    def __init__(self, root):
        self.root = root
        self.job = None
        self.timer = None
        root.title("Files · Šifrování souborů")
        frame = ttk.Frame(root, padding=18)
        frame.pack(fill="both", expand=True)
        frame.columnconfigure(1, weight=1)
        self.mode = tk.StringVar(value="encrypt")
        self.fields = {}
        self.controls = []
        for col, (label, mode) in enumerate((("Zašifrovat", "encrypt"), ("Dešifrovat", "decrypt"))):
            button = ttk.Radiobutton(frame, text=label, value=mode, variable=self.mode,
                                     command=self.refresh)
            button.grid(row=0, column=col, sticky="w")
            self.controls.append(button)
        for row, (key, label) in enumerate((("source", "Vstupní soubor"), ("target", "Nový cíl"),
                                            ("password", "Heslo"), ("confirm", "Potvrdit heslo")), 1):
            ttk.Label(frame, text=label).grid(row=row, column=0, sticky="w")
            entry = ttk.Entry(frame, width=44, show="•" if row >= 3 else "")
            entry.grid(row=row, column=1, sticky="ew", padx=8, pady=4)
            self.fields[key] = entry
            self.controls.append(entry)
            if row <= 2:
                button = ttk.Button(frame, text="Vybrat…", command=lambda k=key: self.pick(k))
                button.grid(row=row, column=2)
                self.controls.append(button)
        ttk.Label(frame, text=WARNING, wraplength=460).grid(row=5, columnspan=3, sticky="w", pady=10)
        self.run = ttk.Button(frame, text="Zašifrovat", command=self.start)
        self.run.grid(row=6, column=1, sticky="e")
        self.controls.append(self.run)
        self.stop = ttk.Button(frame, text="Zrušit", command=self.cancel)
        self.stop.grid(row=6, column=2)
        self.status = tk.StringVar(value="Vyberte vstup a nový výstupní soubor.")
        ttk.Label(frame, textvariable=self.status, wraplength=480).grid(row=7, columnspan=3, sticky="w", pady=8)
        root.bind("<Escape>", lambda event: self.cancel())
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.refresh()

    def refresh(self):
        for widget in self.controls:
            widget.state(["disabled" if self.job else "!disabled"])
        self.stop.state(["!disabled" if self.job else "disabled"])
        if self.mode.get() == "decrypt":
            self.fields["confirm"].state(["disabled"])
        self.run.configure(text="Zašifrovat" if self.mode.get() == "encrypt" else "Dešifrovat")

    def pick(self, key):
        chooser = filedialog.askopenfilename if key == "source" else filedialog.asksaveasfilename
        options = {} if key == "source" else {"confirmoverwrite": False}
        path = chooser(parent=self.root, title="Vyberte vstup" if key == "source" else "Vyberte nový cíl",
                       **options)
        if path:
            self.fields[key].delete(0, "end")
            self.fields[key].insert(0, path)

    def error(self, exc):
        if isinstance(exc, OSError):
            self.status.set("Chyba souboru. Zkontrolujte cestu, oprávnění a podporu dočasných souborů "
                            f"na cílovém disku (chyba {exc.errno}).")
        else:
            self.status.set(str(exc))

    def start(self):
        if self.job:
            return
        data = {key: entry.get() for key, entry in self.fields.items()}
        try:
            if self.mode.get() == "encrypt" and data["password"] != data["confirm"]:
                raise ValueError("Zadaná hesla se liší.")
            self.job = Job(self.mode.get(), data["source"], data["target"], data["password"])
        except (OSError, ValueError) as exc:
            self.error(exc)
            return
        for key in ("password", "confirm"):
            self.fields[key].state(["!disabled"])
            self.fields[key].delete(0, "end")
        self.status.set("Zpracovávám soubor…")
        self.refresh()
        self.timer = self.root.after(40, self.poll)

    def poll(self):
        self.timer = None
        if self.job.process.poll() is None:
            self.timer = self.root.after(40, self.poll)
            return
        try:
            self.job.finish()
            self.status.set("Uloženo: " + os.path.abspath(self.fields["target"].get()))
        except (OSError, ValueError) as exc:
            self.error(exc)
        self.job = None
        self.refresh()

    def cancel(self):
        if self.job:
            self.root.after_cancel(self.timer)
            self.job.cancel()
            self.job = None
            self.timer = None
            self.status.set("Zrušeno. Výstup nebyl vytvořen.")
            self.refresh()

    def close(self):
        self.cancel()
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    Window(root)
    root.mainloop()
