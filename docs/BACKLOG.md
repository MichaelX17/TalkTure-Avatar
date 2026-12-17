# Backlog

## Active Queue

| id | title | assignee | status | notes |
| :--- | :--- | :--- | :--- | :--- |
| - | (Queue empty) | - | - | All V1 backlog items completed |

## Completed

| id | title | assignee | status | notes |
| :--- | :--- | :--- | :--- | :--- |
| TT-001 | Scaffold `obs-plugintemplate` CMake, `buildspec.json`, `.clang-format` | gemini:cd19 | done | Added `CMakeLists.txt`, `buildspec.json`, `.clang-format`, `CMakePresets.json`, `.gitignore`; `git init -b main`; `cmake --preset linux-x86_64` resolved `OBS::libobs` |
| TT-002 | Implement `AvatarFSM` (Silent/Quiet/Loud + hold) & Catch2 tests | gemini:4e8a | done | Added pure C++17 `src/avatar-fsm.{hpp,cpp}` and `tests/test-avatar-fsm.cpp`; 7/7 Catch2 tests pass on `linux-x86_64` and `linux-asan` |
| TT-003 | Wire `obs_volmeter_t` & `gs_image_file_t` in `talkture_source` | gemini:cc7b | done | Added `src/talkture-source.{hpp,cpp}` and `src/plugin-main.cpp`; lock-free `obs_volmeter_t` + OBS 33/31 image API compat; clean build on `linux-x86_64` and `linux-asan` |
| TT-004 | Add `obs_properties_t` UI & `data/locale/en-US.ini` | gemini:9deb | done | Added `talkture_get_properties` (sorted audio source dropdown, 3 image pickers, dB/hold sliders) in `src/talkture-source.cpp` and `data/locale/en-US.ini`; clean build & 7/7 tests on `linux-x86_64` and `linux-asan` |
| TT-005 | Linux runtime + ASan/leak verification in OBS Studio | gemini:c73f | done | Fixed AB-BA mutex/graphics deadlock in `src/talkture-source.cpp`; installed to `~/.config/obs-studio/plugins/talkture/`; verified OBS 33.0.1 load + full `libobs` ASan/UBSan/LSan runtime (`bnum_allocs() == 0`, 0 plugin leaks) |
| TT-006 | Add GitHub Actions CI (Linux T1, Windows T2, macOS T3) | gemini:c73f | done | Populated `buildspec.json` OBS 31.1.1 + `obs-deps` 2025-07-11 SHA-256 hashes; added MSVC `NOMINMAX`, macOS `.plugin` locale bundling, cached Windows x64 + macOS Universal CI & Release jobs; verified green on GitHub Actions run `49986016037` |
