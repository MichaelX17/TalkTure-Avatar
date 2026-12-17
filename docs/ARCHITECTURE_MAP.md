# Architecture Map

## Module Map (Target)
- `CMakeLists.txt` / `buildspec.json` — `obs-plugintemplate` C++17 build & OBS deps
- `.clang-format` — code style enforcement
- `src/plugin-main.cpp` — `OBS_DECLARE_MODULE()`, registers `talkture_source`
- `src/avatar-fsm.hpp/.cpp` — pure C++17 dB threshold + hold hysteresis state machine (`Silent | Quiet | Loud`)
- `src/talkture-source.hpp/.cpp` — OBS source lifecycle, `obs_volmeter_t` callback, `obs_properties_t`, `gs_image_file_t` rendering
- `tests/test-avatar-fsm.cpp` — Catch2 unit tests for `AvatarFSM` (no OBS runtime required)

## Data Flow
1. User selects microphone (`audio_source`) and 3 images in `talkture_source` properties.
2. `obs_volmeter_t` callback receives peak/magnitude dB on OBS audio thread; stores latest dB in `std::atomic<float>` (lock-free, no allocations).
3. OBS `video_tick(seconds)` reads atomic dB, runs `AvatarFSM::update(db, dt_ms)`, selects `Silent | Quiet | Loud`.
4. OBS `video_render()` draws the active `gs_image_file_t` texture via `gs_effect_t`.

## Settings Schema (`obs_data_t` — no SQL DB)

| key | type | default | purpose |
| :--- | :--- | :--- | :--- |
| `audio_source` | string | `""` | OBS audio source name to monitor |
| `img_silent` | path | `""` | Required image path for `No Talking` (`Silent`) |
| `img_silent_blink` | path | `""` | Optional image path for `No Talking (Blinking)` |
| `img_quiet` | path | `""` | Optional image path for `Talking` (`Quiet`) |
| `img_quiet_blink` | path | `""` | Optional image path for `Talking (Blinking)` |
| `img_loud` | path | `""` | Optional image path for `Talking Loud` (`Loud`) |
| `img_loud_blink` | path | `""` | Optional image path for `Talking Loud (Blinking)` |
| `quiet_db` | double | `-45.0` | dB threshold for `No Talking -> Talking` |
| `loud_db` | double | `-20.0` | dB threshold for `Talking -> Talking Loud` |
| `hold_ms` | int | `150` | Release hold time (ms) before stepping down |
| `blink_interval_ms` | int | `4000` | Average natural blink interval (ms; `0` disables) |
| `blink_duration_ms` | int | `150` | Blink closed-eye duration (ms) |
| `render_width` | int | `0` | Custom output width in px (`0` = native) |
| `render_height` | int | `0` | Custom output height in px (`0` = native) |

## External Dependencies
- `libobs` (from OBS Studio / `obs-plugintemplate` `buildspec.json`)
- `Catch2` v3 (unit tests via CMake `FetchContent` / `find_package`)
- `clang-format` (formatting check)
