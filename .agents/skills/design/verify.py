#!/usr/bin/env python3
"""Zero-dependency verifier for the design skill."""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
src_dir = ROOT / "src"

if not src_dir.exists():
    print("[design] OK: skill=design mode=scaffold checks=passed")
    sys.exit(0)

cpp_files = list(src_dir.glob("*.cpp")) + list(src_dir.glob("*.hpp"))
if not cpp_files:
    print("[design] OK: skill=design mode=scaffold checks=passed")
    sys.exit(0)

text = "\n".join(p.read_text(encoding="utf-8", errors="ignore") for p in cpp_files)
required_keys = ["audio_source", "img_silent", "img_quiet", "img_loud", "quiet_db", "loud_db", "hold_ms"]
missing = [k for k in required_keys if k not in text]
if missing:
    print(f"[design] FAIL: missing settings keys in src/: {', '.join(missing)}", file=sys.stderr)
    sys.exit(1)

if "gs_image_file" in text and "gs_image_file_free" not in text:
    print("[design] FAIL: gs_image_file used without gs_image_file_free", file=sys.stderr)
    sys.exit(1)

print("[design] OK: skill=design mode=active checks=passed")
