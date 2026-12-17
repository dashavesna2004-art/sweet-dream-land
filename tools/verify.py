"""Check the upstream dependency archives without unpacking or building."""
import hashlib
from pathlib import Path
base = Path(__file__).resolve().parents[1] / "deps"
for line in (base / "SHA256SUMS").read_text(encoding="ascii").splitlines():
    expected, name = line.split()
    if hashlib.sha256((base / name).read_bytes()).hexdigest() != expected:
        raise SystemExit("SHA-256 mismatch: " + name)
    print("OK", name)
