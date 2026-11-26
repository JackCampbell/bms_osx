#!/usr/bin/env python3
"""Run the native probe in a separate process for each VCS shader."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess
import sys

WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-render")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vcs_directory")
    parser.add_argument("output_directory")
    parser.add_argument("--jobs", type=int, choices=range(1, 5), default=2)
    parser.add_argument("--match", default=".")
    parser.add_argument("--timeout", type=int, default=900,
                        help="Maximum seconds to spend on an individual file")
    args = parser.parse_args()
    for name in (args.vcs_directory, args.output_directory):
        if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]*", name):
            parser.error("supply directory names within the lane build root")
    vcs = WORK / args.vcs_directory
    output = WORK / args.output_directory
    output.mkdir()
    files = sorted((file for file in vcs.glob("*.bin") if re.search(args.match, file.stem)),
                   key=lambda file: file.stat().st_size)

    def run(file):
        executable = WORK / "shaders-arm64"
        error_log = output / (file.stem + ".log")
        with error_log.open("w") as err:
            try:
                result = subprocess.run([executable, vcs, file.stem], stdout=subprocess.PIPE,
                                        stderr=err, text=True, timeout=args.timeout)
            except subprocess.TimeoutExpired:
                return f"{file.stem} timed out", True
        if result.returncode != 0:
            return f"{file.stem} exited={result.returncode}", True
        summary = result.stdout.strip()
        return summary, " failed=0" not in summary

    failed = not files
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        with (output / "summary.txt").open("w") as stream:
            for summary, error in pool.map(run, files):
                print(summary, file=stream, flush=True)
                failed |= error
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
