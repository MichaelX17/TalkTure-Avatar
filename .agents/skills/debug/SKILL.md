---
name: debug
description: OBS Studio logs, ASan/UBSan builds, and volmeter/texture leak triage.
---

# Debug Skill (OBS Diagnostics)

## Scope
OBS Studio runtime logs, Linux ASan/UBSan CMake builds, and `obs_volmeter_t` / `gs_image_file_t` leak or crash triage.

## Rules
- Check OBS logs (`~/.config/obs-studio/logs/`) before guessing plugin load failures.
- Test Linux changes with AddressSanitizer/UndefinedBehaviorSanitizer when debugging crashes or leaks.
- Verify plugin unload cleanly detaches signals and frees `obs_volmeter_t` and `gs_image_file_t`.

## Verify
- Run: `python3 .agents/skills/debug/verify.py`
- Expected: `[debug] OK: toolchain=ready`
