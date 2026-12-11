"""Build the Win32 dmxedit dependency from the official Lua 5.1.1 archive."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "win"))
import build

SHA256 = "c5daeed0a75d8e4dd2328b7c7a69888247868154acbda69110e97d4a6e17d1f0"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--output", type=Path, default=Path(build.REPO) / "lib/common/lua.lib")
    args = parser.parse_args()
    out = args.output.resolve()
    if out.exists():
        parser.error(f"{out} already exists")
    with args.archive.open("rb") as stream, tempfile.TemporaryDirectory() as tmp:
        if hashlib.sha256(stream.read()).hexdigest() != SHA256:
            parser.error("expected the official lua-5.1.1.tar.gz")
        stream.seek(0)
        src = Path(tmp)
        with tarfile.open(fileobj=stream, mode="r:gz") as archive:
            for member in archive:
                path = Path(member.name)
                if member.isfile() and path.parent == Path("lua-5.1.1/src") and path.suffix in {".c", ".h"}:
                    (src / path.name).write_bytes(archive.extractfile(member).read())
        units = sorted(f for f in src.glob("*.c") if f.name not in {"lua.c", "luac.c", "print.c"})
        if len(units) != 29:
            raise RuntimeError("unexpected Lua source list")

        def run(tool, flags):
            subprocess.run([os.path.join(build.WINE_BIN, "wine"), build.tool(tool),
                            "/nologo", *flags], cwd=src, env=build.env(), check=True)

        # The engine headers declare Lua functions with C++ linkage.
        run("cl", ["/c", "/TP", "/EHsc", "/O2", "/MT", "/Gy", "/arch:SSE", "/fp:fast",
                   "/Oy-", "/Z7", "/D_CRT_SECURE_NO_WARNINGS", *(f.name for f in units)])
        run("lib", ["/OUT:lua.lib", *(f.stem + ".obj" for f in units)])
        out.parent.mkdir(parents=True, exist_ok=True)
        with out.open("xb") as dest:
            dest.write((src / "lua.lib").read_bytes())


if __name__ == "__main__":
    main()
