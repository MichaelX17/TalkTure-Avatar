---
name: release
description: Push to production and create a formal GitHub Release ("TalkTure Avatar - vX.Y.Z") with incremented version and zero emojis.
---

# Release Skill

Trigger phrases: `"make the push and create a new release"`, `"push to production and release"`, `"bump version and release"`.

## Procedure
1. **Pre-flight**:
   - Check `git status` and `git remote -v`. If `origin` is missing, stop and ask the user for the GitHub repository URL.
   - Run `cmake --build --preset linux-x86_64 && ctest --preset linux-x86_64 --output-on-failure` and all `.agents/skills/*/verify.py` scripts. Abort if any fail.
2. **Determine Next Version (`X.Y.Z`)**:
   - Fetch tags (`git fetch --tags 2>/dev/null || true`) and check latest release via `gh release list --limit 1` (if `gh` is available) or `git tag -l "v*" --sort=-v:refname | head -n 1`.
   - Read current `"version"` in `buildspec.json`.
   - If a previous `vX.Y.Z` release/tag exists, increment `PATCH` by `1` (`vX.Y.(Z+1)`), unless the user explicitly requested a minor/major bump. If no tags exist yet, use `buildspec.json` `"version"`.
   - Update `"version"` in `buildspec.json` to `X.Y.Z`.
3. **Prepare Formal Release Notes (NO EMOJIS)**:
   - Inspect commits since the previous tag (`git log <prev_tag>..HEAD --no-merges --pretty=format:"- %s"`).
   - Write formal, factual release notes (Summary, Changes, Verification). Strictly **no emojis**.
4. **Commit, Tag, and Push to Production**:
   - Stage changes and commit: `git commit -m "chore(release): vX.Y.Z"`.
   - Create annotated tag: `git tag -a "vX.Y.Z" -m "TalkTure Avatar - vX.Y.Z"`.
   - Push branch and tag: `git push origin "$(git branch --show-current)" && git push origin "vX.Y.Z"`.
   - Pushing `vX.Y.Z` triggers `.github/workflows/release.yml` to build and publish `"TalkTure Avatar - vX.Y.Z"`.
   - If `gh` is installed and authenticated, update the release notes with the prepared formal notes: `gh release edit "vX.Y.Z" --title "TalkTure Avatar - vX.Y.Z" --notes-file <notes.md>`.

## Verify
- Run: `python3 .agents/skills/release/verify.py`
- Expected: `[release] OK: version=<X.Y.Z> workflow=ready`
