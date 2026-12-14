"""Find the .fxc that builds a given VCS name in a stdshaders tree (buildshaders.bat naming)."""
import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
TREES = {
    "repo": REPO / "materialsystem/stdshaders",
    "portal2": Path("/Volumes/Expansion/mac-ports/archive/valve-src/portal2/materialsystem/stdshaders"),
    "l4d2": Path("/Users/yashsingh/Downloads/l4d2_src/materialsystem/stdshaders"),
}
_listing = {}


def files(tree):
    if tree not in _listing:
        root = TREES[tree]
        _listing[tree] = {p.name.lower(): p.name for p in root.glob("*.fxc")} if root.is_dir() else {}
    return _listing[tree]


def candidates(vcs_name):
    m = re.match(r"(.*)_(ps|vs)(\d+b?)$", vcs_name, re.I)
    if not m:
        return []
    base, stage, ver = m.group(1).lower(), m.group(2).lower(), m.group(3).lower()
    names = [f"{base}_{stage}{ver}.fxc", f"{base}_{stage}2x.fxc", f"{base}_{stage}xx.fxc"]
    if ver == "30":
        names += [f"{base}_{stage}20b.fxc", f"{base}_{stage}20.fxc"]
    if ver == "20b":
        names += [f"{base}_{stage}20.fxc"]
    return names


def find(tree, vcs_name):
    listing = files(tree)
    for name in candidates(vcs_name):
        if name in listing:
            return TREES[tree], listing[name]
    return None
