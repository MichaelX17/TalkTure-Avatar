---
name: design
description: OBS properties UI, locale strings, and gs_image_file_t avatar rendering.
---

# Design Skill (OBS UI & Rendering)

## Scope
`obs_properties_t` source settings UI, `data/locale/*.ini` strings, and `gs_image_file_t` texture lifecycle/rendering.

## Rules
- Match every property key in `docs/ARCHITECTURE_MAP.md` (`audio_source`, `img_silent`, `img_quiet`, `img_loud`, `quiet_db`, `loud_db`, `hold_ms`).
- Initialize/free `gs_image_file_t` under `obs_enter_graphics()` / `obs_leave_graphics()`.
- Preserve image aspect ratio and handle missing/unloaded image paths without crashing `video_render`.

## Verify
- Run: `python3 .agents/skills/design/verify.py`
- Expected: `[design] OK: skill=design mode=<scaffold|active> checks=passed`
