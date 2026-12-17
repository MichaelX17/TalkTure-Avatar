#!/usr/bin/env python3
"""Zero-dependency verifier for local Linux debug/build toolchain."""
import shutil
import sys

REQUIRED = ["cmake", "g++", "python3"]
OPTIONAL = ["clang-format", "ctest", "gdb"]

missing_req = [t for t in REQUIRED if shutil.which(t) is None]
if missing_req:
    print(f"[debug] FAIL: missing required tools: {', '.join(missing_req)}", file=sys.stderr)
    sys.exit(1)

missing_opt = [t for t in OPTIONAL if shutil.which(t) is None]
note = f" (optional missing: {', '.join(missing_opt)})" if missing_opt else ""
print(f"[debug] OK: toolchain=ready{note}")
