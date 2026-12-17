---
name: structure
description: obs-plugintemplate layout, CMake/CTest, clang-format, and multi-OS CI.
---

# Structure Skill (Build & Layout)

## Scope
`obs-plugintemplate` layout, CMake/CTest targets, `buildspec.json`, `.clang-format`, and multi-OS CI (Linux T1, Windows T2, macOS T3).

## Rules
- Keep Linux Tier 1 CMake builds working without Windows/macOS-only assumptions.
- Format all C/C++ edits with `clang-format` when `.clang-format` exists.
- Keep `AGENTS.md` (<=60L), `docs/*`, and `.agents/*` within line budgets.

## Verify
- Run: `python3 .agents/skills/structure/verify.py`
- Expected: `[structure] OK: skill=structure budgets=ok links=ok`
