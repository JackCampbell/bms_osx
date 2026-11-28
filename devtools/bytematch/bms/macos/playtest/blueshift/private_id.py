"""Give a test stage's bms_osx a private same-length bundle identifier (as parity/capture.py's isolate_identifier does),
so it never writes into the user's Metal cache, and get-task-allow so sample/lldb can attach to a stalled test game.
usage: private_id.py <stage> <scratch dir>"""
import hashlib, plistlib, subprocess, sys
from pathlib import Path
RETAIL = "com.crowbarcollective.blackmesa"
stage = Path(sys.argv[1]).resolve(); scratch = Path(sys.argv[2])
launcher = stage / "bms_osx"
ident = "com.crowbarcollective.bsh" + hashlib.sha256(str(stage).encode()).hexdigest()[:6]
assert len(ident) == len(RETAIL)
ent = subprocess.run(["codesign", "-d", "--entitlements", "-", "--xml", str(launcher)], capture_output=True, check=True).stdout
data = launcher.read_bytes()
assert data.count(RETAIL.encode()) >= 1, "no retail identifier"
scratch.mkdir(parents=True, exist_ok=True); plist = scratch / "entitlements.plist"
entitlements = plistlib.loads(ent) if ent.strip() else {}
entitlements["com.apple.security.get-task-allow"] = True
plist.write_bytes(plistlib.dumps(entitlements))
launcher.unlink(); launcher.write_bytes(data.replace(RETAIL.encode(), ident.encode())); launcher.chmod(0o755)
cmd = ["codesign", "--force", "--sign", "-", "--options", "runtime", "--identifier", ident]
cmd += ["--entitlements", str(plist)]
subprocess.run(cmd + [str(launcher)], check=True, capture_output=True)
out = subprocess.run(["codesign", "-dv", str(launcher)], capture_output=True, text=True).stderr
assert f"Identifier={ident}" in out and RETAIL.encode() not in launcher.read_bytes()
print(ident)
