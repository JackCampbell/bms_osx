"""Compare generated PCM and Speex packets through the Win32 IVoiceCodec factory."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

import probe_studiorender as probe


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate", type=Path)
    candidate = parser.parse_args().candidate
    build = probe.build
    scratch = Path(tempfile.mkdtemp(prefix="speex-check-")).resolve()
    print("Private output", scratch, flush=True)
    src = probe.prepare(scratch, {}, ())
    (src / "engine").symlink_to(probe.ROOT / "engine")
    project = src / "audio"
    (project / "Release").mkdir(parents=True)
    shutil.copyfile(probe.HERE / "check_speex.cpp", project / "check_speex.cpp")
    retail = Path(build.DEPOT) / "bin"
    original = retail / "vaudio_speex.dll"
    if candidate.samefile(original):
        raise ValueError("Candidate resolves to the retail DLL")
    shutil.copyfile(retail / "tier0.dll", project / "tier0.dll")
    shutil.copyfile(original, project / "original.dll")
    shutil.copyfile(candidate, project / "candidate.dll")
    log = str(project / "build.log")
    probe.serial_run("audio", "cl", ["/nologo", "/c", "/MT", "/O2", "/DWIN32", "/DCOMPILER_MSVC",
                                     r"/I..\engine", r"/I..\public", r"/I..\public\tier1", "check_speex.cpp"], log)
    probe.serial_run("audio", "link", ["/nologo", "/OUT:check.exe", "check_speex.obj", "kernel32.lib"], log)
    subprocess.run([str(Path(build.WINE_BIN) / "wine"), "check.exe"],
                   env=build.env(), cwd=project, timeout=45, check=True)


if __name__ == "__main__":
    main()
