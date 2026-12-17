---
trigger: always_on
---

# Project Rules

## Safety Invariants
- **No `rm`:** Never delete files/dirs with `rm`; move obsolete files to archive or ask user.
- **Backup before destructive ops:** Copy or commit before overwriting/refactoring working code or build configs.
- **Ask before contract changes:** Ask user before changing `obs_data_t` setting keys, `talkture_source` ID, or `buildspec.json` deps.
- **Real-time audio safety:** Never allocate, block, or take mutexes inside `obs_volmeter_t` callbacks (use `std::atomic`).

## Token Rules
- Do not restate the user prompt.
- Never re-output file contents already in context.
- Summarize diffs; never paste raw diffs unless the user asks.
- Do not re-read files already summarized in `docs/STATUS.md` unless editing them.
- `docs/STATUS.md` `Recent Decisions` updates are append-only; prune entries >30 days old.
- If a response would exceed ~400 lines, split and ask before continuing.
