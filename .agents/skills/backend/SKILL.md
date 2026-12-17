---
name: backend
description: C++17 obs_volmeter_t audio hook, dB hysteresis FSM, and Catch2 unit tests.
---

# Backend Skill (Audio & State)

## Scope
C++17 audio monitoring (`obs_volmeter_t`), dB threshold + hold hysteresis FSM (`AvatarFSM`), and Catch2 unit tests.

## Rules
- Keep `AvatarFSM` free of `libobs` headers so Catch2 tests run headless on any OS.
- Pass dB values from `obs_volmeter_t` callback to render/tick via `std::atomic<float>` (no locks/allocs on audio thread).
- Always detach/destroy `obs_volmeter_t` cleanly on source destroy or audio-source switch.

## Verify
- Run: `python3 .agents/skills/backend/verify.py`
- Expected: `[backend] OK: skill=backend mode=<scaffold|active> checks=passed`
