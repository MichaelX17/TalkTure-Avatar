# Project Status

## Current Focus
Added automated release workflow (`.agents/skills/release/SKILL.md` + `.github/workflows/release.yml` + `.github/workflows/ci.yml` for Linux T1). Next: configure `origin` remote + initial commit/release, or extend `TT-006` with Windows T2 / macOS T3 CI.

## Blockers
- None for build/test (`libobs` resolved natively via `/usr/lib/cmake/libobs` from OBS Studio 33.0.1).
- Note: `clang-format` and `ninja` are not installed on local Linux host (presets use Unix Makefiles; install `clang-format` when ready for local format checks).

## Recent Decisions
- `2026-12-16`: Stack set to C++17, `obs-plugintemplate`, CMake, `clang-format`, Catch2 via CTest.
- `2026-12-16`: OS priority tiers: Linux (Tier 1), Windows (Tier 2), macOS (Tier 3).
- `2026-12-16`: V1 scope: `talkture_source` with `Silent`, `Quiet`, `Loud` frames via `obs_volmeter_t` + `gs_image_file_t`.
- `2026-12-16`: Zero-dep Python 3 chosen for `.agents/skills/*/verify.py`; `GEMINI.md` aliases `AGENTS.md`.
- `2026-12-16`: Added YAML frontmatter to `.agents/skills/*/SKILL.md` and `trigger: always_on` to `.agents/rules/project.md`.
- `2026-12-16`: Initialized git repo (`main`); `CMakeLists.txt` reads `buildspec.json`, uses `OBS::libobs` + `CMakePresets.json` (`linux-x86_64`, `linux-asan`, `windows-x64`, `macos`).
- `2026-12-16`: `AvatarFSM` steps up immediately, resets hold on sustain/attack, releases to target state after `hold_ms`, and sanitizes `NaN`/negative `dt_ms`/inverted thresholds.
- `2026-12-16`: `talkture_source` uses lock-free `std::atomic<float>` for `obs_volmeter_t` peak dB and `#if LIBOBS_API_MAJOR_VER >= 33` for `gs_image_file_ex_t` / `gs_image_file_t` compat.
- `2026-12-16`: `talkture_get_properties` enumerates sorted `OBS_SOURCE_AUDIO` inputs (preserving missing selections as disabled), 3 image file pickers, `-96..0 dB` sliders, and `0..2000 ms` hold slider localized via `data/locale/en-US.ini`.
- `2026-12-16`: `talkture_update` and `talkture_destroy` stage/swap `AvatarImageSlot` outside `state_mutex` before calling `obs_enter_graphics()`, preventing AB-BA deadlock with `talkture_video_render`.
- `2026-12-17`: Added `release` skill and `.github/workflows/{ci,release}.yml` for formal, emoji-free `"TalkTure Avatar - vX.Y.Z"` GitHub Releases triggered by `v*.*.*` tags.

## Last Handoff
Gemini 4 Hydrogen | 2026-12-17T00:57:00-04:00
Added `.agents/skills/release/{SKILL.md,verify.py}`, `.github/workflows/ci.yml` (Linux T1), and `.github/workflows/release.yml` (`TalkTure Avatar - vX.Y.Z` formal releases).
Verified all 5 skill verifiers (`backend`, `design`, `structure`, `debug`, `release`).
Next: add `origin` git remote when ready to push and cut the first release, or add Windows T2 / macOS T3 jobs to CI (`TT-006`).

## Next 3 Actions
1. Claim `TT-006`: add GitHub Actions CI (Linux T1, Windows T2, macOS T3) in `.github/workflows/`.
2. Create initial git commit for V1 once CI workflow is in place.
3. Optional: install `clang-format` locally to run formatting verification.
