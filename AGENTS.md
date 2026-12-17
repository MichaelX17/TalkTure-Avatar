# TalkTure Agent Entry

Native OBS Studio plugin: audio-reactive multi-state avatar (`Silent` / `Quiet` / `Loud`).

## Stack
- **Language / Build:** C++17, `obs-plugintemplate` + CMake, `clang-format`
- **Tests / Verify:** Catch2 via CTest (core logic); Python 3 (`verify.py` per skill)
- **Targets:** Linux (Tier 1), Windows (Tier 2), macOS (Tier 3)

## Read First
1. [docs/STATUS.md](docs/STATUS.md) — current focus, blockers, recent decisions, last handoff
2. [docs/AI_WORKFLOW.md](docs/AI_WORKFLOW.md) — onboarding, BACKLOG claim protocol, handoff checklist
3. [docs/BACKLOG.md](docs/BACKLOG.md) — task queue (`id | title | assignee | status | notes`)
4. [docs/ARCHITECTURE_MAP.md](docs/ARCHITECTURE_MAP.md) — modules, audio-to-render data flow, `obs_data_t` schema

## Rules
- [.agents/rules/project.md](.agents/rules/project.md) — safety invariants and strict token rules (mandatory)

## Skills
- [backend](.agents/skills/backend/SKILL.md) — `obs_volmeter_t`, dB hysteresis FSM, Catch2 (`python3 .agents/skills/backend/verify.py`)
- [design](.agents/skills/design/SKILL.md) — OBS properties UI & `gs_image_file_t` rendering (`python3 .agents/skills/design/verify.py`)
- [structure](.agents/skills/structure/SKILL.md) — `obs-plugintemplate`, CMake, `clang-format`, CI (`python3 .agents/skills/structure/verify.py`)
- [debug](.agents/skills/debug/SKILL.md) — OBS logs, ASan/UBSan, leak/crash triage (`python3 .agents/skills/debug/verify.py`)
- [release](.agents/skills/release/SKILL.md) — version bump, push to production, formal GitHub Release (`python3 .agents/skills/release/verify.py`)
