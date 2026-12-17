# TalkTure Avatar

Native C++17 OBS Studio plugin for audio-reactive, multi-state PNG/GIF avatars.

## Features

- **Six Avatar Image Slots**:
  - `No Talking (Required)`
  - `No Talking (Blinking) (Optional)`
  - `Talking (Optional)`
  - `Talking (Blinking) (Optional)`
  - `Talking Loud (Optional)`
  - `Talking Loud (Blinking) (Optional)`
- **Graceful Fallback**: Only `No Talking` is required; any omitted optional slot falls back cleanly to the active speech or base state without snapping the mouth shut during blinks.
- **Natural Randomized Blinking**: Configurable average blink interval (`blink_interval_ms`, 0 disables) with +/-35% timing jitter and configurable blink duration (`blink_duration_ms`).
- **Audio Hysteresis FSM**: Configurable `Talking` (`quiet_db`) and `Talking Loud` (`loud_db`) dB thresholds with a release hold timer (`hold_ms`) to prevent rapid flicker.
- **Custom Output Resolution**: Configurable `Output Width` and `Output Height` (`0` uses the active image's native dimensions).
- **Real-Time Audio Safe**: Uses `obs_volmeter_t` with a lock-free `std::atomic<float>` bridge and supports animated GIFs (`gs_image_file_ex_t` / `gs_image_file_t`).

## Settings Reference

| Setting | Key | Default | Description |
| :--- | :--- | :--- | :--- |
| Audio Source | `audio_source` | `""` | OBS audio source to monitor |
| No Talking (Required) | `img_silent` | `""` | Required base avatar image |
| No Talking (Blinking) | `img_silent_blink` | `""` | Optional blinking image when silent |
| Talking | `img_quiet` | `""` | Optional image above Talking threshold |
| Talking (Blinking) | `img_quiet_blink` | `""` | Optional blinking image when talking |
| Talking Loud | `img_loud` | `""` | Optional image above Talking Loud threshold |
| Talking Loud (Blinking) | `img_loud_blink` | `""` | Optional blinking image when talking loud |
| Talking Threshold | `quiet_db` | `-45.0` | Peak dB threshold for `No Talking -> Talking` |
| Talking Loud Threshold | `loud_db` | `-20.0` | Peak dB threshold for `Talking -> Talking Loud` |
| Release Hold Time | `hold_ms` | `150` | Hold duration (ms) before stepping down |
| Blink Interval | `blink_interval_ms` | `4000` | Average interval (ms) between blinks (`0` disables) |
| Blink Duration | `blink_duration_ms` | `150` | Duration (ms) of each blink |
| Output Width | `render_width` | `0` | Custom output width in px (`0` = native) |
| Output Height | `render_height` | `0` | Custom output height in px (`0` = native) |

## Installation

### Linux (x86_64)

1. Download `talkture-vX.Y.Z-linux-x86_64.tar.gz` from the Releases page.
2. Extract the archive into `~/.config/obs-studio/plugins/talkture/`:
   ```bash
   mkdir -p ~/.config/obs-studio/plugins/talkture
   tar -xzf talkture-vX.Y.Z-linux-x86_64.tar.gz --strip-components=1 -C ~/.config/obs-studio/plugins/talkture
   ```
3. Restart OBS Studio and add a **TalkTure Avatar** source to your scene.

### Windows (x64)

1. Download `talkture-vX.Y.Z-windows-x64.zip` from the Releases page.
2. Extract the archive into your OBS Studio installation directory (typically `C:\Program Files\obs-studio\`) so `obs-plugins\64bit\talkture.dll` and `data\obs-plugins\talkture\locale\en-US.ini` are placed in their respective folders.
3. Restart OBS Studio and add a **TalkTure Avatar** source to your scene.

### macOS (Apple Silicon & Intel Universal)

1. Download `talkture-vX.Y.Z-macos-universal.tar.gz` from the Releases page.
2. Extract `talkture.plugin` into `~/Library/Application Support/obs-studio/plugins/`:
   ```bash
   mkdir -p ~/Library/Application\ Support/obs-studio/plugins
   tar -xzf talkture-vX.Y.Z-macos-universal.tar.gz -C ~/Library/Application\ Support/obs-studio/plugins
   ```
3. Restart OBS Studio and add a **TalkTure Avatar** source to your scene.

## Building from Source

### Requirements
- CMake 3.22+
- C++17 compiler (`g++` or `clang++`)
- `libobs-dev` (OBS Studio development headers)

### Linux Release Build & Tests
```bash
cmake --preset linux-x86_64
cmake --build --preset linux-x86_64 --parallel
ctest --preset linux-x86_64 --output-on-failure
```

### Linux ASan + UBSan Build & Tests
```bash
cmake --preset linux-asan
cmake --build --preset linux-asan --parallel
ctest --preset linux-asan --output-on-failure
```
