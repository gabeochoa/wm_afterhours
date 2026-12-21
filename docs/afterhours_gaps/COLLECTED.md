# Collected afterhours gaps

Re-collected 2026-12-14 by copying every gap file found under `~/p/`
verbatim into this directory (first collection 2026-11-28), with one
scoped refresh since: Hanabi's two files were re-copied on 2026-12-20
from `hanabi` at `44875a88`, because Hanabi alone had filed a large
new round against the fifth collection's library. No other source was
re-checked in that refresh, so the rest of the directory still speaks
for 2026-12-14. No triage, dedup, or status update was done here; see
`STATUS.md`, `PRIORITIZED.md`, and `../AFTERHOURS_GAPS.md` for that,
including the fourth collection and the Hanabi round there. To
re-collect: copy each source over its file below and re-check the
exclusions. Files are byte-identical to their sources at collection
time (verified with `cmp`).

## Sources

| Collected file | Source under `~/p/` | Lines |
|---|---|---|
| `afterhours-gaps.md` | `afterhours/afterhours_gaps.md` (the library's own list, from Cartographer) | 50 |
| `afterhours-todo.md` | `afterhours/todo.md` (library's own follow-ups) | 315 |
| `afterhours-online.md` | `afterhours-online/docs/gaps.md` | 356 |
| `armchair_coach-puzzle.md` | `armchair_coach/puzzle/afterhours_gaps.md` | 87 |
| `armchair_coach-puzzle-design-docs.md` | `armchair_coach/puzzle/design/docs/afterhours_gaps.md` | 1003 |
| `armchair_coach-puzzle-focus-gaps.md` | `armchair_coach/puzzle/design/docs/afterhours-focus-gaps.md` | 267 |
| `cartographer.md` | `cartographer/docs/engineering/afterhours_gaps.md` | 869 |
| `cartographer-raylib.md` | `cartographer/docs/engineering/raylib_afterhours_gaps.md` | 638 |
| `endless-dance-chaos.md` | `endless-dance-chaos/afterhours_gaps.md` | 260 |
| `floatinghotel.md` | `floatinghotel/docs/afterhours-gaps.md` | 2799 |
| `hanabi.md` | `hanabi/afterhours_gaps.md` | 15641 |
| `hanabi-index.md` | `hanabi/afterhours_gaps_index.md` | 1158 |
| `kart-afterhours.md` | `kart-afterhours/docs/afterhours_gaps.md` | 295 |
| `mailboy.md` | `mailboy/afterhours_gaps.md` | 385 |
| `MyNameChef.md` | `MyNameChef/afterhours_gaps.md` | 289 |
| `pharmasea.md` | `pharmasea/afterhours_gaps.md` | 1330 |
| `plant-the-wasteland.md` | `plant-the-wasteland/afterhours_gaps.md` | 259 |
| `pong-afterhours.md` | `pong-afterhours/afterhours_gaps.md` | 131 |
| `pumpkin-beachball.md` | `pumpkin-beachball/afterhours_gaps.md` | 890 |
| `pumpkin-beachball-online-docs.md` | `pumpkin-beachball/docs/afterhours-online-gaps.md` | 768 |
| `pumpkin-beachball-online-notes.md` | `pumpkin-beachball/notes/afterhours-online-gaps.md` | 618 |
| `tetr-afterhours.md` | `tetr-afterhours/afterhours_gaps.md` | 33 |
| `voice_ah.md` | `voice_ah/afterhours_gaps.md` | 121 |
| `wordproc.md` | `wordproc/docs/afterhours-gaps.md` | 26 |

Total: 28,588 lines across 24 files. `cartographer-requests.md` (11
lines) predates these collections and has no single source file; it was
left as-is.

## What changed in this collection

- 2026-12-20, Hanabi only: `hanabi.md` (14,155 → 15,641 lines) and
  `hanabi-index.md` (907 → 1,158). The old copy ended at #601, and the
  source now runs to #671 with a maintainer list up front in the
  index, four of the new entries already fixed upstream, and several
  older entries corrected in place rather than refiled. Hanabi was
  clean at `44875a88` and pinned to afterhours `cc889090`, so the copy
  is a committed state read against nearly the current library.

- New: `plant-the-wasteland.md` (a new consumer, "Replant", which
  wasn't in the who-uses list either), `tetr-afterhours.md` (Tetr had
  no gap file before), `cartographer-raylib.md` (the November 30
  raylib audit, which the December 2 synthesis read in place but
  nobody had copied), and `afterhours-gaps.md` (the library's own
  50-line list, skipped last time).
- Refreshed: `cartographer.md` (741 → 869 lines), `mailboy.md`
  (250 → 385), `pharmasea.md` (1,202 → 1,330), and
  `pong-afterhours.md` (63 → 131, rewritten after its bump to main).
- Unchanged: the other sixteen files were already byte-identical to
  their sources. Most of those projects haven't committed anything
  since December 2, so the copies aren't stale; the projects are
  quiet.

Two warnings carry over or start here. The November 28 mailboy refresh
dropped the 2026-10-19 zig ReleaseSafe root-cause entry, because the
source file no longer contains it; that version survives in this
repo's git history. And `voice_ah.md` matches a source that's dirty in
its own repo, so the copy is the working tree, not a committed state.

## Deliberately excluded

- `hanabi/puffin_gaps.md` — Hanabi-vs-Puffin feature gaps, not afterhours gaps.
- `kart-afterhours/.claude/worktrees/*/docs/afterhours_gaps.md` — four
  identical 135-line older snapshots of the kart file; the live file above
  supersedes them.
- Vendored copies. Every consumer carries the library's own
  `vendor/afterhours/afterhours_gaps.md`, and Pumpkin vendors
  `afterhours-online`; both sources are collected above.
- Other afterhours-named documents (`wordproc/docs/afterhours-feature-requests.md`,
  `break-ross/afterhours_betterment.md`, the various upgrade plans and
  bump reports). None has changed since the December 2 collection read
  them, and gap mentions scattered in other repos' `todo.md` files and
  in `afterhours/tests/downstream_gaps_test.cpp` still aren't
  standalone gap files.
- Consumers with no gap file: `prime_pressure` (bumped to `ef3e135`
  and adopted the wrappers without filing anything), `pixels` (its
  December specs became Replant, above), `break-ross`, `webhelper`,
  `template`, and top-level `armchair_coach`. `autohike` isn't a
  consumer anymore, and the `cartographer-rf-*` forks no longer exist.
