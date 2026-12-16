"""Drive fxcserver.exe (d3dx9_42 under Wine, headless) from Python."""
import os
import shutil
import struct
import subprocess
from pathlib import Path

# BMS_FXC_WORK: the folder setup.sh filled (bin/ with fxcserver.exe and the D3DX DLLs, prefix/ the Wine prefix).
WORK = Path(os.environ.get("BMS_FXC_WORK", Path.home() / ".cache/bms_fxc"))
# Retail's compiler, and d3dx9_31 (9.15.779) for shaders retail built with the older 5.04.00.3900, which
# no available D3DX matches: the closest compiler gives the same programs up to scheduling.
D3DX = {"d3dx9_42": "d3dx9_42.dll", "d3dx9_31": "d3dx9_31.dll"}
# BMS_FXC_WINE: a 64-bit Wine (wine64, or wine from Wine 9+); default: wine64 on PATH.
WINE = Path(os.environ.get("BMS_FXC_WINE") or shutil.which("wine64") or "wine64")
# No display, audio or desktop integration drivers: nothing can open a window or take focus.
OVERRIDES = "winemac.drv=d;winex11.drv=d;wineandroid.drv=d;winecoreaudio.drv=d;winepulse.drv=d;" \
            "mscoree=d;mshtml=d;winemenubuilder.exe=d;explorer.exe=d;d3dx9_42=n;d3dcompiler_42=n"


def wine_env():
    env = dict(os.environ)
    env.update(WINEPREFIX=str(WORK / "prefix"), WINEDEBUG="-all", WINEDLLOVERRIDES=OVERRIDES,
               DISPLAY="", WINEARCH="win64")
    return env


def winpath(path):
    return "Z:" + str(Path(path).resolve()).replace("/", "\\")


def _s(text):
    data = text.encode("latin-1")
    return struct.pack("<I", len(data)) + data


class Server:
    def __init__(self, d3dx="d3dx9_42"):
        self.dll = WORK / "bin" / D3DX[d3dx]
        self.start()

    def start(self):
        self.proc = subprocess.Popen([str(WINE), str(WORK / "bin/fxcserver.exe"), winpath(self.dll)],
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE, env=wine_env(),
                                     stderr=subprocess.DEVNULL)

    def _read(self, n):
        data = self.proc.stdout.read(n)
        if len(data) != n:
            raise RuntimeError("fxcserver exited")
        return data

    def request(self, op, directory, source, profile, defines):
        msg = struct.pack("<I", op) + _s(winpath(directory)) + _s(source) + _s(profile)
        msg += struct.pack("<I", len(defines)) + b"".join(_s(k) + _s(str(v)) for k, v in defines)
        try:
            return self._exchange(msg)
        except (OSError, RuntimeError):
            # The compiler crashed on this input: report it and continue with a fresh process.
            self.proc.kill()
            self.proc.wait()
            self.start()
            return 0x80004005, b"", "fxcserver crashed"

    def _exchange(self, msg):
        self.proc.stdin.write(msg)
        self.proc.stdin.flush()
        hr, = struct.unpack("<I", self._read(4))
        n, = struct.unpack("<I", self._read(4))
        out = self._read(n)
        n, = struct.unpack("<I", self._read(4))
        errors = self._read(n)
        return hr, out, errors.rstrip(b"\0").decode("latin-1")

    def compile(self, directory, source, profile, defines):
        return self.request(1, directory, source, profile, defines)

    def preprocess(self, directory, source, profile, defines):
        return self.request(2, directory, source, profile, defines)

    def disassemble(self, code):
        self.proc.stdin.write(struct.pack("<II", 3, len(code)) + code)
        self.proc.stdin.flush()
        hr, = struct.unpack("<I", self._read(4))
        n, = struct.unpack("<I", self._read(4))
        listing = self._read(n)
        self._read(4)
        return listing.rstrip(b"\0").decode("latin-1")

    def close(self):
        self.proc.stdin.close()
        self.proc.wait()

