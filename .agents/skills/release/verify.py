#!/usr/bin/env python3
"""Zero-dependency verifier for the TalkTure release skill and workflow."""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
errors = []

buildspec_path = ROOT / "buildspec.json"
version = None
if not buildspec_path.exists():
    errors.append("missing buildspec.json")
else:
    try:
        data = json.loads(buildspec_path.read_text(encoding="utf-8"))
        version = data.get("version", "")
        if not re.match(r"^\d+\.\d+\.\d+$", version):
            errors.append(f"buildspec.json version '{version}' is not semver X.Y.Z")
    except Exception as exc:
        errors.append(f"invalid buildspec.json: {exc}")

workflow_path = ROOT / ".github" / "workflows" / "release.yml"
if not workflow_path.exists():
    errors.append("missing .github/workflows/release.yml")
else:
    wf_text = workflow_path.read_text(encoding="utf-8")
    if "TalkTure Avatar - " not in wf_text:
        errors.append("release.yml missing 'TalkTure Avatar - ' release title format")

if errors:
    for err in errors:
        print(f"[release] FAIL: {err}", file=sys.stderr)
    sys.exit(1)

print(f"[release] OK: version={version} workflow=ready")
