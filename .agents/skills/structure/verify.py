#!/usr/bin/env python3
"""Zero-dependency verifier for harness structure, line budgets, and links."""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
BUDGETS = {
    "AGENTS.md": 60,
    "GEMINI.md": 6,
    "docs/STATUS.md": 150,
    "docs/ARCHITECTURE_MAP.md": 200,
    "docs/AI_WORKFLOW.md": 120,
    "docs/BACKLOG.md": 80,
    ".agents/rules/project.md": 80,
    ".agents/skills/backend/SKILL.md": 50,
    ".agents/skills/design/SKILL.md": 50,
    ".agents/skills/structure/SKILL.md": 50,
    ".agents/skills/debug/SKILL.md": 50,
    ".agents/skills/release/SKILL.md": 50,
}

errors = []
for rel, limit in BUDGETS.items():
    p = ROOT / rel
    if not p.exists():
        errors.append(f"missing {rel}")
        continue
    text = p.read_text(encoding="utf-8")
    lines = len(text.splitlines())
    if lines > limit:
        errors.append(f"{rel}: {lines} lines > budget {limit}")
    if rel.endswith("SKILL.md") and not re.match(r"^---\n(?=.*^name:\s*\S)(?=.*^description:\s*\S).*?\n---", text, re.S | re.M):
        errors.append(f"{rel}: missing YAML frontmatter (name, description)")

agents_text = (ROOT / "AGENTS.md").read_text(encoding="utf-8") if (ROOT / "AGENTS.md").exists() else ""
for target in re.findall(r"\[[^\]]+\]\(([^)]+)\)", agents_text):
    if not (ROOT / target).exists():
        errors.append(f"broken link in AGENTS.md: {target}")

if errors:
    for err in errors:
        print(f"[structure] FAIL: {err}", file=sys.stderr)
    sys.exit(1)

print("[structure] OK: skill=structure budgets=ok links=ok")
