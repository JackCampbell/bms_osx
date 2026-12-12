"""Compare PCM output of a scoped Win32 build with retail. Requires numpy and soundfile."""
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile

import numpy as np
import soundfile as sf


def fixture(path, channels):
    rate = 44100
    t = np.arange(rate * 4) / rate
    signal = np.column_stack([0.8 * np.sin(t * 2 * np.pi * hz) for hz in (440, 673)[:channels]])
    # Seeded noise makes enough Ogg pages for forward seeks in a short clip.
    signal += np.random.default_rng(42).uniform(-0.1, 0.1, signal.shape)
    sf.write(path, signal, rate, format="OGG", subtype="VORBIS")
    data = path.read_bytes()
    pos = 0
    granules = []
    while pos < len(data):
        if data[pos:pos + 4] != b"OggS":
            raise ValueError("Invalid Ogg page")
        count = data[pos + 26]
        granule = int.from_bytes(data[pos + 6:pos + 14], "little", signed=True)
        if granule > 0:
            granules.append(granule)
        pos += 27 + count + sum(data[pos + 27:pos + 27 + count])
    if len(granules) < 3:
        raise ValueError("Fixture needs at least three audio pages")
    return str(granules[1])


def main():
    import probe_studiorender as probe

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate", type=Path)
    args = parser.parse_args()
    build = probe.build
    scratch = Path(tempfile.mkdtemp(prefix="vorbis-check-")).resolve()
    print("Private output", scratch, flush=True)
    src = probe.prepare(scratch, {}, ())
    project = src / "audio"
    (project / "Release").mkdir(parents=True)
    shutil.copyfile(probe.HERE / "check_vorbis.cpp", project / "check_vorbis.cpp")
    retail = Path(build.DEPOT) / "bin"
    for lib in ("libogg.dll", "libvorbis.dll", "tier0.dll"):
        shutil.copyfile(retail / lib, project / lib)
    shutil.copyfile(retail / "vaudio_vorbis.dll", project / "original.dll")
    shutil.copyfile(args.candidate, project / "candidate.dll")
    files = ["mono.ogg", "stereo.ogg"]
    seeks = [fixture(project / name, i) for i, name in enumerate(files, 1)]
    log = str(project / "build.log")
    probe.serial_run("audio", "cl", ["/nologo", "/c", "/MT", "/O2", "/I..\\public", "check_vorbis.cpp"], log)
    probe.serial_run("audio", "link", ["/nologo", "/OUT:check.exe", "check_vorbis.obj", "kernel32.lib"], log)
    subprocess.run([str(Path(build.WINE_BIN) / "wine"), "check.exe", *files, *seeks],
                   env=build.env(), cwd=project, timeout=45, check=True)


if __name__ == "__main__":
    main()
