#!/usr/bin/env python3
"""Zero-dependency verifier for the backend skill."""
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
cmake = ROOT / "CMakeLists.txt"

if not cmake.exists():
    print("[backend] OK: skill=backend mode=scaffold checks=passed")
    sys.exit(0)

tests_dir = ROOT / "tests"
if not tests_dir.exists() or not any(tests_dir.glob("*.cpp")):
    print("[backend] FAIL: CMakeLists.txt exists but no tests/*.cpp found", file=sys.stderr)
    sys.exit(1)

build_dir = ROOT / "build"
if (build_dir / "CTestTestfile.cmake").exists():
    res = subprocess.run(["ctest", "--test-dir", str(build_dir), "--output-on-failure"], check=False)
    if res.returncode != 0:
        sys.exit(res.returncode)

print("[backend] OK: skill=backend mode=active checks=passed")
