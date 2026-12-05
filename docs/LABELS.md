# Repository Labels

Automation-relevant labels and their consumers (verified 2026-11-26).
The full live inventory (including issue-triage and contribution labels) is
declared in `.github/settings.yml` (`labels:`), which mirrors the Labels API
so a Probot Settings apply is a no-op. Do not add labels here that settings
does not declare and no automation consumes.

## Automation consumers

| Label(s) | Consumer |
| --- | --- |
| `build`, `ci`, `core`, `bittorrent`, `plugins`, `installer`, `translations`, `skins`, `third-party`, `documentation`, `dependencies` | `.github/labeler.yml` (changed-file detection on PRs) |
| `npm`, `vcpkg`, `github-actions` (plus `dependencies`) | `.github/dependabot.yml` (ecosystem update PRs) |
| `stage:live-test` | `.github/scripts/pr-phase.py` and `.github/workflows/build.yml` — switches a PR from the cheap Draft lane onto full x64 + Win32 Release builds and EnvyTests |
| `priority: P0` / `P1` / `P2` | Manual triage (P0 blocks Preview 1 / security / crash; P1 important soon after; P2 later) |
| `stale` | `.github/workflows/stale.yml` |
| `renovate`, `codex`, `Amazon Q development agent` | Legacy / bot-applied markers; keep for historical filtering |

Also declared in `.github/settings.yml` (manual / issue triage; not
labeler-applied): `bug`, `enhancement`, `question`, `duplicate`, `invalid`,
`wontfix`, `triage`, `area: build`, `area: ci/cd`, `javascript`, `major`,
`good first issue`, `help wanted`.

## PR lifecycle: `stage:live-test`

Maintainer-only. Agents must not apply it (PR workflow in `AGENTS.md`);
it is the switch the maintainer uses to run real Windows validation on a
stabilized PR before marking it Ready.

## Not currently defined

The following labels were previously recommended but do not exist in the
repository and no automation reads them: `risk: low|medium|high`,
`needs: local-vs-build`, `blocked: toolchain`, `area: ci`, `area: protocols`,
`area: security`, `area: docs`, `work-in-progress`, `blocked`,
`ready-for-review`, `needs-triage`, `breaking-change`. If one is needed,
add it to `.github/settings.yml` first (with a color and description), then
reference it here.
