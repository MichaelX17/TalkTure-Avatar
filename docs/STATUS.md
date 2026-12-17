# Project Status

## Current Focus
`TT-006` complete (all V1 backlog items done). GitHub Actions CI verified green across Linux x86_64, Windows x64, and macOS Universal (run `49986016037`); releasing `TalkTure Avatar - v0.1.0` with all three platform archives.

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
Gemini 4 Neon | 2026-12-17T01:48:00-04:00
Completed `TT-006`: populated `buildspec.json` OBS 31.1.1 / `obs-deps` 2025-07-11 hashes, updated `CMakeLists.txt` (Windows `NOMINMAX`, macOS `.plugin` locale bundling), `CMakePresets.json`, `README.md`, and `.github/workflows/{ci,release}.yml` for Linux, Windows x64, and macOS Universal.
Verified green across all 3 platforms on GitHub Actions (`49986016037`) and all 5 skill verifiers locally.
Re-created tag `v0.1.0` to publish `TalkTure Avatar - v0.1.0` with Linux, Windows, and macOS archives.

## Next 3 Actions
1. Confirm `TalkTure Avatar - v0.1.0` Release artifacts on GitHub Releases.
2. Collect user feedback / V2 backlog items (e.g., animated expressions, bounce/motion effects, hotkeys).
3. Optional: install `clang-format` locally to run formatting verification.
