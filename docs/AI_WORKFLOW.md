# AI Workflow

## Session Start
1. Read `AGENTS.md` (or `GEMINI.md` -> `AGENTS.md`).
2. Read `docs/STATUS.md` and `docs/BACKLOG.md`.
3. Read only the `SKILL.md` file(s) needed for your task.
4. Do not re-read files already summarized in `STATUS.md` unless editing them.

## Claiming Work (Multi-AI Safe)
1. Pick a `todo` row in `docs/BACKLOG.md` with `assignee == -`.
2. Edit `docs/BACKLOG.md` FIRST: set `assignee` to `<ai>:<4-char-id>` (e.g. `gemini:a1b2`), `status` to `in_progress`, and target file paths in `notes`.
3. Never edit files listed in another active claim's `notes`. On conflict, abort claim and pick another `todo` row.
4. Stale claims >24h without a matching `Last Handoff` may be reclaimed by noting `reclaimed from <prev>` in `notes`.

## Status Updates
- Update `docs/STATUS.md` on phase changes, new blockers, or architecture decisions.
- `Recent Decisions` is append-only (YYYY-MM-DD, max 10 items); prune entries >30 days old.

## Session-End Handoff Checklist
1. Update `docs/BACKLOG.md` (`done` or release back to `todo` with progress notes).
2. Update `docs/STATUS.md`: `Current Focus`, `Blockers`, `Next 3 Actions`, `Recent Decisions` (if any), and `Last Handoff` (`<AI> | <ISO-8601> | max 3 lines`).
3. Update `docs/ARCHITECTURE_MAP.md` only if modules, data flow, or `obs_data_t` keys changed.
4. Run relevant `python3 .agents/skills/<skill>/verify.py` (and `ctest` once code exists).
5. Report changed paths + verification output only (no raw diffs or file dumps).
