# Afterhours gaps

Current work is in [todo.md](../todo.md). Entries below retain causes, workarounds
and closure checks. Source-only findings need reproduction before implementation;
old line numbers describe the reviewed snapshot. Completed fixes are summarized
in [history](history.md). Consumer source paths are relative to `~/p/`.

## Who uses afterhours (one line each, `~/p/` checkouts)

So a gap's "also hits" can be judged at a glance. Apps that are not
games are marked as such; the `template` skeleton and the library
itself are not listed.

- `pong-afterhours` — minimal Pong; the smallest example of the ECS plus input/window plugins.
- `tetr-afterhours` — falling-block puzzler.
- `kart-afterhours` ("Cart Chaos") — kart racer with track select and round rules.
- `pumpkin-beachball` — Slime Volleyball-style game, pumpkins vs beachball, with online multiplayer.
- `mailboy` — first-person on-rails package delivery through a 90s office, roguelike runs.
- `pharmasea` ("Pub Panic!") — multiplayer pub: serve drink orders against the clock.
- `MyNameChef` — cooking game on the supermarket template, with a battle server.
- `prime_pressure` — typing warehouse-boxing game in the Cook Serve Delicious mould.
- `cartographer` — first-person 3D valley: explore, survey, journal, and a museum of found models.
- `plant-the-wasteland` ("Replant") — incremental farming on a 512–1024² field, Sokol/Metal plus web; the one consumer that uses `graphics::run` callbacks with no ECS at all.
- `armchair_coach` — baseball management: run the team from the dugout and call the plays.
- `armchair_coach/puzzle` ("Broadcast Operator") — Zachtronics-style broadcast-director node-graph puzzle.
- `endless-dance-chaos` — Mini Metro-style music-festival management ("tower defense, but the towers are bathrooms").
- `break-ross` — incremental game about pretending to drive the Street View car.
- `pixels` — incremental pixel-mining: shoot balls into 50,000 mineable pixels, hunt the golden one.
- `voice_ah` — (toy/app) type a line, pick a voice, hear synthesized mumble speech.
- `webhelper` — (prototype/app) be a spider/fly on a fake browser screen, nudging the human through tasks.
- `floatinghotel` — (app) review-first Git client for reading and commenting on agent-written diffs.
- `hanabi` — (app) native desktop client for AI assistant conversations.
- `wordproc` — (app) word processor (Sokol/Metal, plus an Emscripten web build).
- `wm_afterhours` — (this repo) the UI lab/showcase hosting the example screens these gaps are tried in.

## Top 25 highest-leverage gaps (ranked 2026-11-21)

Ranked by how many projects each unblocks, then by how close the work
already is. Status read from [STATUS.md](afterhours_gaps/STATUS.md) and
the afterhours merge log at `7e7fd4f`; not re-grepped item by item, so
treat a stale status as a prompt to check, not gospel. Most of the
2026-11-15 ranking in [PRIORITIZED.md](afterhours_gaps/PRIORITIZED.md)
has shipped: of the 93 gap PRs cut from it (#78-#170), 86 are merged,
including four of the six Tier 1 clusters (wrapped-text byte ranges #79,
CPU image API #81, durable atomic writes #82, logging contract #83).
What is left, biggest first:


> **Status 2026-12-02:** this ranking is nearly closed — items 1–7, 9–16, 18–20 and 22–25 shipped (see "Shipped since the 2026-11-21 ranking" in the third collection below); #8 and #17 have remainders, and #21 (afterhours-online session layer) is still open.

### Land the open PRs (code exists; rebase, review, merge)

1. **Background jobs with frame-safe delivery** — PR #78 (`gap/jobs`).
   Hanabi, Floatinghotel, MyNameChef. One of the two unmerged Tier 1
   clusters: an owned worker pool handing results back on the ECS
   thread, so three apps stop hand-rolling threads.
2. **E2E gamepad injection** — stranded on `gap/e2e-gamepad` (3 commits):
   PR #86 merged into its stack base `gap/e2e-keys`, not into main, so
   the code never landed and the PR reads closed. Mailboy, Cartographer,
   Pumpkin Beachball. Rebase onto main and open a fresh PR; there is no
   other way to drive a pad in tests.
3. **Gamepad axis activation edges** — PR #89. Cartographer, Pumpkin
   (restated as Pumpkin item O). A held stick currently reads as
   pressed every frame.
4. **Percent-margin autolayout fix** — PR #162. Every UI consumer. Held
   for a wm_afterhours e2e/screenshot pass confirming no visual change;
   run that, then merge.
5. **Hover tint off the click listener** — PR #99. Hanabi, Floatinghotel.
   Clickable containers stop being force-tinted on hover.
6. **Wrap hard-breaks for over-wide words** — stranded on
   `gap/wrap-hard-breaks` like #86 above: PR #138 merged into its stack
   base `gap/wraptext`, and its commits are not in main. Every
   text-heavy consumer: a word wider than the line breaks between
   graphemes instead of overflowing. Rebase and open a fresh PR.
7. **Click count / double-click** — PR #151. Any consumer that wants
   double-click without hand-timing clicks.

### Decide (a decision note with a recommendation exists; picking one makes it a PR)

8. **Tab order by tree/visual position, with scopes and focus groups** —
   [decide-tab-order](afterhours_gaps/decisions/decide-tab-order.md).
   Hanabi, Floatinghotel; Puzzle's focus doc wants the group half.
9. **Focus-scoped shortcut dispatch** —
   [decide-focus-shortcuts](afterhours_gaps/decisions/decide-focus-shortcuts.md).
   Floatinghotel, Cartographer. Chords route from the focused control
   outward, consumed once.
10. **Selectable read-only text** —
    [decide-selectable-text](afterhours_gaps/decisions/decide-selectable-text.md).
    Hanabi, Floatinghotel; recommendation A, now that #79 has landed.
11. **Versioned storage codecs** —
    [decide-storage-codecs](afterhours_gaps/decisions/decide-storage-codecs.md).
    Floatinghotel, MyNameChef, and now Pharmasea (G-P16 settings store,
    G-P18 save envelope); every game with save files next.
12. **`distance_sq` on every backend path** —
    [decide-distance-sq](afterhours_gaps/decisions/decide-distance-sq.md).
    Three projects carry their own copies to delete on bump.
13. **Accessibility names and roles** —
    [decide-accessibility](afterhours_gaps/decisions/decide-accessibility.md).
    Hanabi, WM; the testable half also gives every consumer's E2E a
    stable name to find controls by.
14. **Memory accounting and budgets** —
    [decide-memory-budgets](afterhours_gaps/decisions/decide-memory-budgets.md).
    Hanabi, Floatinghotel. Option 1 is a small PR two caches move onto.
15. **Scrollbar space policy (overlay / reserved gutter)** —
    [decide-scrollbar-policy](afterhours_gaps/decisions/decide-scrollbar-policy.md).
    Hanabi, Floatinghotel.
16. **Slider part styling** —
    [decide-slider-parts](afterhours_gaps/decisions/decide-slider-parts.md).
    Kart, Cartographer; Cartographer deletes its custom slider.
17. **Sokol audio instead of silent silence** —
    [decide-sokol-audio](afterhours_gaps/decisions/decide-sokol-audio.md).
    Any sokol game that wants sound; option 3 (warn) is tiny and removes
    the silent failure everywhere today.

### Build new (no PR yet; several projects asking)

18. **An audio plugin: positional `play_at`, buses, procedural sounds,
    and a test record device.** Cartographer (positional audio, buses),
    Voice_ah (procedural loads, record device), Mailboy (hand-rolled
    the same procedural load), Puzzle (sound wrappers). #144/#146 landed
    the wrapper/lifecycle slice; four projects hand-roll the rest.
19. **Sokol draw-capture, so `expect_drawn` works on Metal.** Hanabi,
    Floatinghotel, Wordproc. Every sokol app's E2E is blind to world
    draws until this exists; Puzzle 21 is the raylib side of the same
    hole.
20. **ECS query scaling: per-component membership lists.** Cartographer's
    valley pass (8.7k entities, every system scanning all of them) and
    Puzzle 14 (the UI plugin at 37% of a frame with no visible UI) are
    the same root. The biggest single perf lever in this file.
21. **afterhours-online session layer: the ECS/session adapter decision,
    snapshot pacing, typed-packet codec.** Pumpkin Beachball and
    Pharmasea are both building networked multiplayer on it; detail in
    the online backlog below.
22. **`SystemManager` profiling hooks + `crash::install`.** Puzzle 9/17
    (which offers its profiler upstream), Cartographer's profiling
    asks, Wordproc's crash handler. Every shipped game wants the crash
    half.
23. **A shipped multi-process / parallel E2E runner.** Pumpkin (item M),
    Pharmasea (G-M4), Cartographer (script headers + parallel runner).
    Each game currently spawns and babysits test processes itself.
24. **Bit-stable `RngStream` across STLs** (Pharmasea G-P12). A specified
    seed hash and draws instead of `std::hash` / `std::uniform_*`;
    netcode and replay checks (Pharmasea, MyNameChef) silently disagree
    across compilers until this lands.
25. **The remaining 2026-10-10 audit defects.** Empty-container divide
    by zero, the NaN progress cast (UB), UTF-8 splitting overruns, paste
    dropping newlines, external text replacement poisoning undo. Most
    of that audit shipped in #156-#168; sweep what is left in the audit
    section below and close it out — these corrupt state silently in
    every consumer.

Below this section is the evidence the ranking came from: the
per-project collections first, then the defect and UI audits, with
fixed entries sunk to the end of their sections.

## Hanabi, 2026-12-20 — adoption of the fifth collection, #602–#671

This is a scoped round, not a sixth collection. Only Hanabi was
re-copied, because only Hanabi had filed anything large since the
fifth collection shipped on 2026-12-19 (that round lives in the
library's own `afterhours_gaps.md`, and its items 1–26 are in).
Hanabi's two files are verbatim in
[hanabi.md](afterhours_gaps/hanabi.md) and
[hanabi-index.md](afterhours_gaps/hanabi-index.md); the index now opens
with a maintainer list written for us, which is the best short read in
the whole directory. Numbers below are Hanabi's.

The timing is what makes this round valuable. The library's
`todo.md` says the next work is a bug and coverage pass, ahead of
another feature collection, partly because current consumers hadn't
exercised the new surface yet and real adoption would teach more than
a speculative API round. Hanabi then adopted it. It bumped to
`cc889090`, built a desktop shell on it — cards, tabs, a backdrop,
settings — and filed what a real window did, with roughly 250 commits
since December 14. The library's main is two commits ahead of that
pin, and both only touch docs (`gaps.md` and `todo.md`), so Hanabi
measured exactly the code we'd change.

The copy we'd been carrying ended at #601. The source runs to #671,
with #604 deliberately unused, which makes 69 new entries. Four are
already fixed upstream, so 65 are live. Hanabi also corrected older
entries in place instead of refiling them, and a few of those
corrections carry renewed asks that belong in the same triage.

Hanabi's own order and the one below differ on purpose. Its maintainer
list ranks by shell parity, which puts colour emoji, user shaders and
glass near the top because those are what a side-by-side capture shows.
The batches below rank by what the library should do next, given the
bug pass already planned and the games that share this code. Silent
failures come first, and the big visual work is grouped as projects
to pick between rather than as items to tick off.

### Already fixed, or corrected in place

- #618 shipped at `cc889090`: dynamic textures and
  `update_texture_rgba`, and Hanabi's backdrop rewrites one texture in
  place now. The residue is #668 below. #605, #606 and #607 were also
  fixed upstream before this round was collected, and #49 and #256
  closed at `c1d0e0b`, so scripted Cmd isn't a gap anymore.
- #81 is partly fixed, #264's Option/Command split landed, #446 reads
  Shift now, #405's precise deltas arrived, and
  `frame_loop::request_frame()` exists for #542. Each one left a
  narrower remainder, and Hanabi filed those remainders as #660, #656
  and the renewed #547 rather than pretending the originals were
  still open.
- #603 is the one entry Hanabi left open only for want of a
  re-capture, so I read it in the current source instead. Its clip
  half has closed since it was filed: `visible_center` in
  `e2e_testing/ui_commands.h` goes through `hit_rect`, which
  intersects every clipping ancestor, so a scrolled-out row has no
  centre to click. What remains is narrower. Nothing intersects the
  window — `was_rendered_to_screen` only checks hiding and
  dimensions — and nothing asks what's painted on top, so a target
  that's off-screen without a clip ancestor, or sitting under an
  overlay, still answers with a point. The other early entries that
  weren't re-read at the new pin — #602, #608, #610, #611, #613, #619
  and #621 — also still check out in the vendored source.

### A. Silent failures and measured cost — do these first

These belong inside the bug and coverage pass the library already
planned, because the plan's whole argument is that a plausible-looking
frame shouldn't hide a failure. Two of them blanked or aborted a real
Hanabi window on December 20, and the rest either draw nothing without
saying so or charge every label for work nobody asked for. None of
them needs a new API shape decided first.

| Gaps | What's wrong | Size |
|---|---|---|
| #652 + #653 | A frame that overruns sokol_gl loses its tail silently; a label touching its clip draws every line it holds | M |
| #654 + #635 + #626 | A zoom opened a pass inside a pass; live-resize presents in another transaction; no opt-out for a negative control | M |
| #636, #619, #661 | Cleanup skipped when nothing is focused; a tight label drops whole lines; the overflow warning counts a margin twice | S each |
| #644 | Neither text widget puts its caret where its glyphs are | M |
| #613 + #622 + #668 | Per-frame allocations per label and per tab order; mips rebuilt for textures that never minify | S–M |
| #621, #602, #642, #650, #641, #670 | Headless glyph answers, GCC build, signed hash UB, a header `static`, a copying accessor, first mouse | S each |

The sokol pair deserves its place at the top. One tall message spent
all 262,144 vertices because the clip is only a scissor, so the tab
bars and docks that draw later simply weren't there, and
`end_drawing` never reads `sgl_error()`. Reading the source made it
slightly worse than filed: `backend_flush_draw_batch` only ends and
reopens a primitive, while the limit check beside it resets its own
counter, so the flush a consumer would reach for doesn't submit
anything. Frame stats with a warn-once, a flush that flushes, and
lines culled to the clip the renderer already computed would close
both halves, and every consumer with a long document in a scroll view
gets the culling whether or not it ever hits the ceiling.

#644 is the item in this batch most likely to move baselines, since
one glyph origin per field changes where carets and selection bands
land everywhere. That's an argument for doing it during a bug pass
with tests in hand, though, rather than for leaving every app to
correct caret geometry by debug name. The allocation items are
smaller and better measured than most performance asks we get:
Hanabi's gate roughly doubled at this pin, home20 going from 796 to
1,480 allocations, and the library's own todo already wants gates a
consumer can trust.

### B. Make the harness see the real thing

The library's pass starts with making its own suite tell the truth,
and Hanabi's testing items are the consumer half of the same job.
Today's two window defects were invisible to every instrument except a
real window, which is exactly the blindness these entries describe.

| Gaps | Ask | Size |
|---|---|---|
| #611, #610, #624, #645 | A parse error instead of an abort; modifiers across a click; `under=` after quoted text; idle waits recognised | S each |
| #603, #625, #638 | Clicks that stay on screen; assertions over a kind name; visible text that knows what's painted over it | S–M |
| #665, #671 | Geometry across time; a caret a script can name and move by byte | M |
| #666 | Presented pixels from the backend | M |

A few of these are ports rather than inventions, since Hanabi already
wrote `assert_all_ui`-shaped commands and geometry marks against the
library's own candidate code. #666 pairs naturally with work the
library has already queued, because sokol's `take_screenshot`
references a symbol that doesn't exist, and a windowed capture that's
honest about what it read would settle both. E2E scripts exist in
eleven consumers, so this batch has the widest reach of any here.

### C. Config doors the presets should have had

A recurring shape in this round is a capability that exists inside the
library with no way to ask for it, or a preset that keeps its size and
colours to itself. The fifth collection found the same thing in the
rating, segmented and form widgets, and Hanabi's settings screen found
the next set. These are the cheapest visible improvements available,
and each one wants a WM lab when it lands.

| Gaps | Ask | Size |
|---|---|---|
| #634 | `with_hit_expand`, since `HasHitExpand` already works | S |
| #632 + #664 | A `ToggleStyle` and a `SegmentedStyle`, with wrapping segments | M |
| #639 + #663 | Scrollbar configuration; disabled as a state apart from its paint | S–M |
| #658 + #615 | `text_area` honouring the caller's padding and colours; a caret choice on external replacement | S–M |
| #614 | A grid column sized to its widest cell | M |

#663 is worth reading beside the library todo's D14b note, which keeps
unifying the disabled appearance as a separate reviewed visual change.
A config door doesn't force that decision. It just stops an app with
its own tokens from lying about the state, which today produces a
control that looks disabled and isn't. #614 sits last here only because
measured tracks touch layout rather than paint, though a table whose
columns are equal because nobody can measure them is a visible cost in
any app that shows one.

### D. Input as events, not as levels

These seven are one medium project wearing several numbers, and they'd
be worse done separately. #637 and #655 are the same missing queue seen
from two sides, since a tap that starts and ends between frames isn't a
click today, and a press during a slow frame gets hit-tested where the
hand ended up. A pointer edge queue carrying point, modifiers and time
closes both. Wheel routing with chaining (#656, plus the axis policy
the renewed #446 wants as a callable function) and a pinch with an
anchor and a phase (#657) belong in the same pass, because all three
change what the backend hands the UI.

The keyboard half is smaller. Exact-modifier chords (#608), default
text chords that claim their key (#649) and the rest of the Cocoa table
(#660) are a keymap sitting, and they're the difference between an app
that feels native and one that feels almost native where a person's
fingers go first. Pinch also has company outside Hanabi: Cartographer
still has to route a pinch to its active view, which is hard to do well
without an anchor.

#609 needs a decision before code. Characters typed at a disabled
field wait in the queue and land in the next field that reads it, but
Hanabi deliberately keeps a backlog typed at a waiting card until its
field is clicked. Draining what a focused disabled field would have
read looks right, whereas clearing the queue every frame would break a
behaviour the entry itself depends on.

### E. Graphics fidelity, in dependency order

| Gaps | Ask | Size |
|---|---|---|
| #629 | A Gaussian shadow whose radius means blur, cached as an alpha texture | M |
| #631 + #669 | Per-corner radii and a continuous curve; a radius spelling for the primitive | M |
| #633 + #640 | A filled and dashed `Path`; dashed borders that follow a corner | M |
| #630 | Clipping that honours the corners a widget declared | L |
| #628 | Backdrop blur behind a translucent card | L |

Order matters more than appetite here. The library already has a real
Gaussian for text, so #629 is mostly giving boxes the same treatment,
and games feel that one as much as apps do. A path type pays for itself
twice, since dashed borders and the dashed chart lines in #612 both
need the stroke underneath. Rounded clipping and glass are the items
that need a mask or a readable windowed frame, which means both
renderers and more than one backend, so they're projects in all but
name. Floatinghotel has asked for corner-aware clipping too, and WM's
own backlog has a virtualized card that can't clip to its radius.

#612's chart half isn't recommended. Bars and a categorical axis are
one app's port of a reference it has to match exactly, and Hanabi
already carries that layout tested on its own side. The library should
take the dashed stroke and leave the chart.

### Projects to pick between, not items to tick off

1. **Colour emoji (#627).** This is the only entry where the screen
   shows different information, because two folders that differ only
   by their emoji read as the same name. Floatinghotel wants it as
   well. A platform fallback provider that rasterises what the loaded
   faces lack looks smaller than decoding `sbix` ourselves, and it
   would cover scripts nobody bundled, but either shape adds an RGBA
   atlas beside the R8 one and teaches measurement about clusters.
2. **User shaders on sokol (#616 + #617).** The backend accepts two
   programs by file name and two uniform names, so Hanabi evaluates its
   backdrop on the CPU for up to about 23 ms a field, and backgrounds a
   person writes don't exist at all. Seven consumers load shaders,
   though the raylib ones aren't blocked, so the honest pitch is backend
   parity plus one app's core.
3. **Text as a family and a layout (#659, the renewed span face, #37).**
   Inline code still can't take the mono face, italics can't lean, and
   underlines, link hits and a streaming caret all re-derive rectangles
   the label already knew. A published text layout is the `PreparedText`
   redesign `docs/architecture.md` already describes, so this is a known
   project with fresh evidence rather than a new idea.
4. **Frame activity and drop destinations (renewed #547, #60).**
   `request_frame()` is one bool, so a backdrop, a fold and a spinner
   each needed hand enumeration, and the file-drop flag hands back bare
   paths with no point or hover. Both are medium platform work with a
   clear shape.
5. **A second window and native views (#620 + #662).** The largest item
   here, because sokol_app is single-window by design and the UI plugin
   keeps one collection and one context above it. Hanabi's own note is
   the useful one: a nonactivating panel with its own UI root would
   cover a surprising amount, and we should say which one an app needs
   first before funding either.

Three more deserve a plain no for now. A compiled core (#648 + #651)
is well measured — Hanabi priced a unit that draws nothing, header by
header — but it changes how the library ships, so it wants its own
decision rather than a place in a batch. World teardown (#647) and a
native input driver (#667) are test infrastructure at project scale,
and the library's todo already cautions that the harness binaries'
isolation may be doing real work against global state. Runner speed
(#646) sits between those and batch B: dispatching several commands in
one frame is most of Hanabi's remaining suite wall clock, though only
the library can name the subset that's safe when a command invalidates
layout.

Two small items are decisions rather than work. #623 would remove the
silent raylib default when a unit declares no backend, which is right
in principle and breaking in practice, so it wants a check of what
consumers actually define before anyone flips it. #643 asks for CPU-time
profiling zones the library places itself, which is genuinely useful
and still the kind of thing that should follow the bugs it's meant to
help find.

### What I'd do

Batch A and B together with the library's planned bug pass, since
they're the same argument from the consumer side and they make every
later batch easier to prove. Batch C next, because it's cheap, visible
and lab-shaped. Then pick one project deliberately — emoji if content
matters most, shaders if backend parity does — rather than starting E,
D and a project at once and finishing none of them well.

## Collected from sibling projects, 2026-12-14 (fourth collection)

Same rules as before, and a much smaller round: six projects have
committed anything since December 2, so this is Cartographer's demo
push and web port, Mailboy's 240fps work, Pharmasea G-M12…G-M15, Pong
and Tetr after their bumps to main, and one new consumer, Replant
(`plant-the-wasteland`). Every gap file under `~/p/` was re-copied
verbatim first (24 files, 26,851 lines, see
[COLLECTED.md](afterhours_gaps/COLLECTED.md)); sixteen of them hadn't
moved at all. Claims below were rechecked against `origin/main`
`5847393e`, which mattered more than usual this round, because
several fresh-looking items were already shipped, already tracked, or
half wrong. Those are filed as corrections at the end rather than as
new asks.

Three clusters are worth reading across projects. The web build is
broken at the first include for three separate games, and two of them
now carry a cloned 885-line telemetry plugin because main's is
GET-only. Startup is the other repeat: Pong wants `graphics::run()`
rebuilt on `graphics::init(Config)`, Tetr wants a runner and names
the open game-runner branch, and Replant couldn't use half the
plugins at all because it has no `SystemManager`. Mailboy's
performance items are the round's only measured UI cost, and they
point at entity count during build, not at rendering.

### Shipped or closed since the third collection

- The backend-neutral low-level draw layer, which the third
  collection called the deepest gap and the thing blocking backend
  swap first, shipped at the function level. Cartographer's audit
  now records that all 302 raylib/rlgl/raymath symbols it calls have
  afterhours equivalents, including VAO/VBO/instancing, framebuffers,
  blend factors, shader arrays and the full raymath surface; what's
  left is migrating call sites, plus the imm-level gradient fill and
  line primitive (PR #256, open) and `with_rotation` layout and hit
  testing. The matrix, pixel and shader rows in Cartographer's
  earlier section are covered the same way.
- JSON is yyjson now (#514), so Mailboy's item 26 and the vendoring
  half of the third collection are dead. Mailboy, Pharmasea and WM
  have all migrated, and `fmt` is still the open half. Pharmasea
  found the first defect in the new plugin, below.
- Pong's rewrite is a useful audit of its own: installable plugins
  and stages, enum-keyed input, typed E2E commands, letterboxed
  present, headless GL with real screenshots, display-scaled fonts
  and the synth beep all landed, and the smallest example is 433
  lines with no vendored code.

### Replant — a consumer with no ECS (`plant-the-wasteland/afterhours_gaps.md`)

Replant is Sokol/Metal plus Emscripten WebGL2, and it drives
`graphics::run` callbacks over plain C++ state, so it's the first
report from outside the ECS shape every other consumer uses. Two
blockers come first, because neither needs a design decision.

- G1, blocker: `crash_handler.h:76,94` still calls the 0-arg
  `emscripten_get_callstack()`, so any translation unit including
  `ah.h` fails on Emscripten 7. This is Mailboy's item 5 from the
  third collection, unchanged on main, and Cartographer's web port
  hit it too; the `tests/web_sim` mock still declares the legacy
  signature, which is why the test passes. Three games now ship a
  shim for a two-line fix.
- G2, blocker: `graphics::take_screenshot` doesn't link on Sokol.
  `backends/sokol/backend.h:1641` declares `metal_take_screenshot`
  as implemented in `sokol_impl.mm`, but no definition exists
  anywhere in the tree, examples included. Replant verified
  rendering with a CPU-side field dump instead. Ship the definition
  in `capture_impl.h`, or document that consumers must provide it.
- G3 and G9, the non-ECS question: toast, modal, settings, UI,
  input, camera and window manager all require a `SystemManager`,
  and E2E custom assertions register handlers on one, so Replant
  hand-rolled toasts, panels with hitboxes, settings inside its own
  save blob, layout rects, raw keycodes and a `--e2e-m2` scenario.
  The ask is thin standalone facades next to the plugins, plus a
  settings serialize-to-string backend for single-blob web saves.
  This is a decision about what the library is, not a missing
  function, and Replant is so far the only consumer in this shape.
- G4, defect: `SoundLibrary` volume is raylib-only. `apply_volume`
  is `(void)name` off raylib and `load_pool` creates no aliases
  there, even though Sokol has working `SetSoundVolume` and
  `LoadSoundAlias`, so bus volumes, per-sound volumes and fades
  silently do nothing and rapid retriggers cut each other off.
  Replant shipped master volume, six pentatonic plucks and a rate
  limiter. Silent no-ops behind a working-looking API are the class
  this list keeps finding.
- G5: `compress_data` still emits stored DEFLATE blocks, so the API
  named compress doesn't shrink a save. The header says so
  honestly and the inflater handles real streams, but Replant wrote
  a PackBits pre-pass for `localStorage` quotas. Emit fixed-Huffman,
  or rename it so nobody finds out from a 5 MB save.
- G6: streaming textures rebuild everything. A rect update on Sokol
  merges into a full readback, re-uploads the image and rebuilds
  the mip chain, and `load_texture_from_pixels` always builds mips,
  so a 1024² pixel-art field can't ask for one mip level, NEAREST,
  and dirty-region uploads. Replant hand-built the `sg_image` and
  sampler, repainting only dirty 64×64 sectors.
- G8 and G10: binary atomic writes with `.bak` rotation and
  read-with-fallback next to `write_string_atomic`, and the vendored
  `sokol_audio` still uses the deprecated `ScriptProcessorNode` on
  web. G8 is small and every game with a save wants it.

### Cartographer — demo push and the web port (`cartographer/docs/engineering/afterhours_gaps.md`)

Most of the demo-push section was already in the third collection in
substance (asset pack, horizon occlusion, memory scratch and heap
trim, look registry, image prefetch, frame recorder), because that
round read the code before the gap file caught up. What's genuinely
new is telemetry's second consumer and the web backend work.

- Telemetry and UUID now have two consumers and one clone.
  Cartographer carries `game_telemetry.h` cloned from Mailboy, plus
  its own `uuid_plugin.h`, a 399-line E2E command pack and 294 lines
  of native HTTPS (`NSURLSession` and `WinHTTP`, because desktop
  builds don't want OpenSSL), about 1,860 lines in all. Main's
  `telemetry.h` is still GET-only over `http://` with no install id.
  The clone is the evidence the third collection didn't have, and
  the local header was written to copy upstream. One fix rides
  along: the Emscripten keepalive hooks need weak linkage or a
  single implementation unit, or they'll duplicate-symbol the
  moment two units include them.
- Web E2E parity is the biggest new ask. Native headless runs the
  suite in seconds at fixed dt, while the browser runs real-time
  `requestAnimationFrame`, background tabs throttle to 1 Hz, and
  valid tests time out. The pieces are concrete: fixed-dt
  multi-stepping per rAF callback, one foreground Chrome per worker,
  script-header parity for `# spawn:` and `# flags:`, capability
  tags such as `# requires: native` so desktop-only tests skip
  cleanly, `tests/screenshots` creation in MEMFS, and a
  `window.__afterhoursE2E` exit hook so harnesses stop scraping
  console strings. That's a runner project rather than a patch.
- Raylib WebGL2 parity, five small defects: `load_texture_depth`
  creates an unsized depth texture WebGL2 rejects, which takes out
  shadow cascades and world depth; the final canvas blit double-blends
  translucent UI and leaks destination alpha into the premultiplied
  canvas, darkening panels by up to 57/255; `HideCursor()` on web
  freezes mouse tracking entirely, so custom-cursor screens can't
  draw; the web toolchain needs the `HEAPF32` family of runtime
  exports or miniaudio throws every audio frame; and a GLSL 330 to
  ES 300 rewrite hook would remove per-game shader wrappers.
- Web storage and threading: `files.cpp` writes saves to volatile
  MEMFS, so settings vanish on reload unless the host mounts IDBFS
  and syncs around every write. This extends Mailboy's web
  persistence item rather than replacing it, and the two games want
  different mechanisms (IDBFS versus a `localStorage` backend),
  which is worth settling once. Browser download and upload helpers
  ride along, since players can't reach MEMFS to send a save.
  Separately, `jobs::Pool` spawns real threads in its constructor,
  so hosts without COOP/COEP headers have no fallback; Cartographer
  guards six sites with `std::launch::deferred` and wants that
  behind one wrapper.
- Smaller demo-push items: running `.e2e` scripts from the in-game
  terminal at 1×–10× (300 lines; terminal and e2e_testing don't
  talk to each other), a world-projected surface material map
  answering `(x, z) -> material_id` in O(1), polyline and polygon
  ambient audio emitters so a river isn't a point, demo versus full
  build feature flags behind one compile-time plus runtime gate, and
  metric/imperial unit formatting. The feature flags and units are
  49 and 19 lines, which is usually a sign they belong in the game.
- `build_font_atlas` on a MEMFS remount, narrowed: main already
  guards missing bytes and missing glyph data with a logged path, so
  the remaining hole is invalid bytes reaching raylib's font
  loaders, where the assertion lives. Validating before the call
  and naming the path and byte count is the ask that survives.

### Mailboy — 240fps UI and rendering (`mailboy/afterhours_gaps.md`)

Items 24–26 were the third collection; 27–30 come from hitting a
4.17 ms frame budget on an M4, and they're measured, which makes
them the strongest performance evidence in this round.

- Item 27: compound widgets cost entities. `toggle_switch` spawns
  four and `slider` about six, the UI runs 35–40 µs per entity, and
  a modest Options modal spent 1.71 ms in `uiSystems.run()` alone.
  Mailboy replaced its toggles and multi-div rows with single-entity
  rows that draw track and knob in `with_on_draw_fg`, cutting Options
  to 0.58 ms and Controls from 0.81 to 0.21 ms. The ask is to draw
  purely visual sub-parts inside the widget instead of spawning
  children for them. Note where the cost is: it's build and layout
  over entities, so render-side caching wouldn't have helped this
  screen.
- Item 28, half corrected: `run_systems_on_ui_entities()` does run
  its passes unconditionally, including dropdown, drag-group,
  scrollbar, tray and shortcut systems on screens that have none of
  them, and a feature bitmask from the build pass is a reasonable
  ask. The other half isn't true on main, because
  `merge_entity_arrays()` already returns immediately when
  `temp_entities` is empty.
- Item 29: `register_render_systems` still defaults to unbatched
  `RenderImm`, so apps have to discover the batched entry point on
  their own. Making batched the default once parity is verified, or
  documenting the tradeoff where people set the UI up, are both
  cheap.
- Item 30: offscreen targets always allocate depth, and nothing
  tells you to clear one. On Apple Silicon, omitting the clear in
  Mailboy's VHS pass cost 2.65 ms at p95 against 0.40 ms with it,
  because TBDR loads the previous colour and depth from RAM. A
  colour-only target for 2D and post passes, plus a clear colour on
  `begin_texture_mode`, is the same attachment-selection ask
  Cartographer's shadow cascades made from the depth side. PR #308
  doesn't cover it, despite the third collection's cross-reference;
  that PR nests texture modes and fixes premultiplied compositing,
  and attachment choice isn't in its diff.

### Pong and Tetr — startup, after bumping to main (`pong-afterhours/afterhours_gaps.md`, `tetr-afterhours/afterhours_gaps.md`)

Both games updated to current main in December and wrote down what
was left, which makes these the cleanest first-use reports since
Puzzle's onboarding. Pong still sets the bar in its own file: three
or more games would have to use an item, and game rules aren't gaps.

- Startup has two paths and neither is complete. `graphics::run()`
  owns the loop and `step_dt`, but headless it creates no
  `HeadlessGL` context or render texture and doesn't present a
  canvas letterboxed; `graphics::init(Config)` creates those, then
  leaves every game to hand-write the loop, dt clamping, E2E
  ticking and the present block, about 45 lines in Pong. Tetr asks
  for the same thing from the other side, since it repeats width,
  height and target fps across `init_window` and
  `WindowManagerPlugin` and hand-writes its loop plus an FPS system,
  and it names `origin/gap/r184-game-runner` (PR #356, open) as the
  possible home. Any runner has to be judged against `ui::run()`,
  which already exists for UI apps and which the README advertises.
- Headless timing: `graphics::get_fps()` returns 0 under
  `RaylibHeadless`, because raylib's window never opened, so Pong
  keeps its own `FrameRateStats`, wall clock and `perf_commands`
  provider just to make the HUD and `expect_fps_above` work. Also,
  `E2EApp::tick()` marks consumed commands for cleanup without
  collecting them, so hosts calling `tick_all()` instead of `run()`
  get false shadowed-command warnings next frame.
- Per-player input: `input::is_pressed(Action)` shrank one system to
  a line, while `ImpulsePaddle` is still 35 lines of collector
  fetching, casts and filtering by gamepad id or keyboard. A
  player-scoped `is_held`/`is_pressed`, or an axis helper over two
  actions, helps every local-multiplayer game.
- `plugins/camera.h` is still raylib-only, with warn-once stubs
  elsewhere, even though `graphics::Camera2D` and backend-agnostic
  `begin_mode_2d` exist. Tetr calls it its last raylib-only
  dependency, and Replant hand-rolled zoom-to-cursor and follow math
  for the same reason, so this one has two consumers asking for
  slightly different halves.
- Small first-use friction: `presets::shake()` sits in
  `animation_presets/basic_presets.h`, which includes `ui_motion.h`,
  so non-UI games copy its keyframes; textures and render targets
  have RAII wrappers but sounds still need manual `UnloadSound`
  before shutdown; every raylib project carries its own `rl.h` shim
  to wrap raylib in a namespace, set `MAGIC_ENUM_RANGE_MAX` and
  silence third-party warnings; and header warnings under
  `-Wshadow -Wconversion -Werror` force pragma and `-isystem`
  workarounds in three projects, all naming the same
  `Track::on_step(float step)` shadow at `track.h:219`.

### Pharmasea — G-M12…G-M15 (`pharmasea/afterhours_gaps.md`)

- G-M12, defect in the new JSON plugin: `Json::value(key, "default")`
  deduces `const char*` and returns a raw pointer into the yyjson
  document, where nlohmann had an overload that gave you an owning
  `std::string`. Storing that value past the handle's lifetime
  dangles, and it's exactly the call shape a migrated consumer
  writes. A `std::string` overload for a `const char*` default
  closes it.
- G-M13: the `track.h:219` shadow above, plus an ignored
  `[[nodiscard]]` result from `trigger.test(delta)` at `timer.h:119`.
- G-M14 and G-M15 belong to `afterhours-online`, not the library.
  `gns_impl.h` has no mutex around its process-wide refcount,
  interface or registries, or around each endpoint's queues, while
  Pharmasea's listen server runs on a background thread and its
  client on the main thread, so adopting `GnsTransport` before
  moving the server tick races on init, callbacks and `pending`.
  Either guard it the way `LocalHub` is guarded, or document it as
  single-thread-only. `kMaxPeers = 4` is also a compile-time
  constant with no override, so spectators or a bigger lobby get
  rejected at the transport before the handshake runs.

### Corrections and deliberate non-filings

- Replant's G7 asks for scalar noise, and main already has it:
  `random::hash01` and `random::value_noise` in `random_engine.h`,
  header-only, backend-free and tested (#484). What's actually
  missing is fBm and Perlin or simplex over them, so only that
  remainder stands, plus a discoverability point, since a new
  consumer looked for `noise.h` and found image generation instead.
- Cartographer's trackpad pinch already shipped as
  `src/gestures_macos.h`, opt-in behind
  `AFTER_HOURS_ENABLE_MACOS_GESTURES`, with `consume_pinch_delta()`
  and an honest zero elsewhere. Its E2E injection command is the
  plausible remainder.
- Gamepad casts are tracked three times over now. Tetr and Pong both
  report `constexpr int` constants meeting raylib enums in
  `ValidInputs` and `GamepadAxisWithDir`, and the third collection
  already filed it under Cartographer's backend remainders; the new
  information is the consumer count, not the gap.
- Quiet projects, rechecked rather than assumed: Hanabi,
  Floatinghotel, Kart, Armchair, Pumpkin, MyNameChef, Wordproc,
  Voice_ah, Endless Dance Chaos, Break-ross, Webhelper and
  afterhours-online have no commits since December 2, and their gap
  files are unchanged. `prime_pressure` bumped to `ef3e135` and
  adopted `RenderTarget`, raw draw and the wrappers without filing
  anything, and `pixels` wrote the milestone specs that became
  Replant. WM's own December work was the yyjson migration and
  wrapper adoption, with no new library ask in it.

## Collected from sibling projects, 2026-12-02 (third collection)

Same rules as the 2026-11-20 collection: one line each, full writeups stay
in the source file, as-reported and not all re-verified. New this round:
Cartographer's 2026-11-30 raylib audit and memory audits, the
2026-12-02 window-units bug, Mailboy's December Web/Emscripten and
plugins-migration audits (items 1–26), Pharmasea's migration audit
G-M01…G-M11, a direct-raylib-call inventory across all consumers
([RAYLIB_WRAP_INVENTORY.md](RAYLIB_WRAP_INVENTORY.md)), Floatinghotel's November 20–27 work,
Kart's re-triaged E2E defects, Puzzle's November 27 onboarding, WM's
pass-2 remake screens and motion catalog, prime_pressure/MyNameChef/
tetr/voice_ah/endless-dance-chaos activity since 2026-11-20, and a
quiet-project recheck against current main. Main was rechecked at
`0e9da886` for every candidate; open-PR cross-refs below were verified
open (draft) on 2026-12-02. Two distinctions matter throughout:
several Kart and Floatinghotel items were already collected in their
per-project snapshots under `docs/afterhours_gaps/` but never reached
this synthesis body, so they are new here, not new upstream; and
Mailboy/Pharmasea items below were collected from their source
files directly (the parallel scanner for that pair degenerated;
every claim was re-verified on main). Several scanner "new" claims turned out partially shipped on main
(gamepad constants, `format_binding()`, `os::appearance()`,
`draw_radial_glow`, `invert_scroll`, single-line caret scroll, eased
scroll), so only their remainders are filed, as updates. Re-checked
with no new library asks: Hanabi (no commits since 2026-11-20; its
2026-09-30 file was already collected, and dormant proof patches
22/25/265/30/305 have since landed — see Shipped) and autohike
(no longer an afterhours consumer — see Deliberate non-filings).
`cartographer-rf-footsteps/` and `cartographer-rf-swim-sound/` still
hold copies of Cartographer's file and are not collected twice.

### Shipped since the 2026-11-21 ranking

The Top 25 above is nearly closed; per-item status is in the ranking
delta that accompanies this collection. In short: #1 jobs (#78),
#3 axis edges (#89), #4 percent-margin (#162), #5 hover tint (#99)
and #7 click count (#151, plus `input::MultiClick` #490) merged
2026-11-21…24; the two stranded items landed by re-land, not rebase —
#2 gamepad injection as #174 and #6 wrap hard-breaks as #175 (the
original #86/#138 merged only into their stack bases `gap/e2e-keys`/
`gap/wraptext`; all three stranded branches are deleted). The Decide
tier shipped as #176–#185 (tab order/tree+scopes, `distance_sq`,
storage codecs, accessibility names/roles, byte-budgeted caches,
focus shortcuts, sokol-audio stub deletion, slider parts, scrollbar
gutter, selectable text), and the Build-new tier as #186 audio
(buses/`play_at`/procedural/test recording, plus #201/#212/#338/#405/
#448/#449/#451/#475 follow-ups), #187 bit-stable RNG, #188+#459 ECS
membership lists, #189 sokol draw-capture, #190 profiling +
`crash::install`, #191/#206 parallel E2E runner, and #204/#205 (the
2026-10-10 audit sweep, verified defect-by-defect on main). What
remains of the ranking is #8's remainder (visual tab ordering, focus
groups), #17's device half (sokol audio warns but does not play),
and #21 (afterhours-online session layer, separate repo; the
library-side session reset #319, canonical snapshots #321 and
budgeted incremental loader #323 have merged).

Beyond the ranking, these tracked asks shipped and their consumer
workarounds are deletable on bump: the Cartographer November 23
wrapper batch (#476 default-font measure, #485 mouse-injection
parity, #482 headless simulated time, #478 `right_down`/`right_up`,
#483 current/next script info, #488 `CursorMode`, #490 MultiClick,
#475 music wrappers, #481 `draw_cylinder_ex` + sized
`get_world_to_screen`, #487 `resize_render_target`, #489
`update_texture_rgba`/`read_texture_rgba` on raylib, #484
`hash01`/`value_noise` + math helpers, #497 headless font-atlas
segfault fix, #233 `RawTextEdit`), the November-audit subsystems
(`app_states`/`Reveal`, `SceneLights` broadcast core, lighting
zones, skeletal, tunable, `RenderView`, `bug_note`, blob shadows,
settings presets, sound buses/`play_at`, `WorldLabel`, glTF bounds,
terminal imm overlay, keyed `virtual_list` anchors #273/#276/#268,
raylib per-codepoint font fallback, `with_text_offset` #471,
text stroke/shadow/glow #472, subtree rotation #474, borderless +
`TraceLogLevel` #495, separate blend factors #498), the headless
raylib default-font fix (Kart's preload override and Puzzle's
`set_default_font` workaround), Kart's checkbox-row overflow,
labelled-slider fit/styling and square focus ring under
`disable_rounded_corners`, Puzzle's thread-safe `log_file` and
256-component budget, Voice_ah's overlay band
(`overlay::OVERLAY_BASE=1000`; `DROPDOWN_LAYER` deletable) and the
whole procedural-audio cluster, endless-dance-chaos's
`wait_until`/`retry_with` replacement for its `eventually_*`
machinery, prime_pressure's letterboxed present (`present.h`;
`LetterboxLayout.h` deletable), Floatinghotel's clip-aware E2E
visibility, measured variable-height/folded virtual lists,
wall-clock pending-command deadlines and snapped-extent scroll
math (#101), Wordproc's September 14 platform/test list (headless
sokol `run()`, async dialogs, web crash reporting, atomic writes,
harness args, right-button injection, clipboard provider, sokol
capture) and menu marks/bounded scroll/X placement, Pumpkin's A–O
rendering/E2E list, and Hanabi proof patches 22/25/265/30/305.
Remainders of partially shipped items are filed as updates below,
not re-filed as new.

### Cartographer — raylib audit, memory audits, window units (`cartographer/docs/engineering/afterhours_gaps.md`, `cartographer/docs/engineering/raylib_afterhours_gaps.md`)

The November 23 batch is already filed centrally
(`docs/afterhours_gaps/afterhours-todo.md:53-84`) and mostly shipped
(see above); the genuinely new material is the November 30 raylib
audit (7,660 sites / 486 names), the November 28/30 memory audits,
and the December 2 window section — the only `afterhours_gaps.md`
text absent from the central snapshot. New asks, biggest first:

- Asset archive VFS: `files::mount_pack(path)` plus embedded-overlay
  discovery (explicit → exe-embedded → macOS bundle Resources →
  sidecar), with every loader (image/model/font/audio/settings/
  translation) reading through it. Today the game ships a 593-line
  CPAK pack (`cartographer/src/asset_pack.cpp`, `asset_pack.h:9-44`)
  whose pack-first reads only reach raylib loaders because it
  hijacks `SetLoadFileDataCallback`/`SetLoadFileTextCallback`
  (`asset_pack.cpp:460-464`) under a malloc-ownership contract;
  main `src/plugins/files.h` has no archive container at all.
- Terrain rendering scale: conservative horizon occlusion culling
  (128-bin azimuth elevation horizon over a heightfield, zero
  false-cull invariant, large-structure occluders;
  `cartographer/src/horizon_occlusion.h:13-30`, measured −24%…−40%
  cards drawn; main has frustum tests only), hierarchical LOD
  stand-ins (per-64–128 m chunk cluster cards past ~400 m, canopy
  shell past ~800 m, dithered blend, baked contact-shadow
  colormap; `cartographer/docs/engineering/2026-11-20-static-world-rendering.md`
  §3–4 — draw count becomes O(chunks), distinct from per-instance
  LOD bands), and custom packed per-instance attributes beyond
  mat4+tint (20-byte `PackedGrass`, atlas cell + bounding radius +
  cutout in spare matrix rows; main `InstanceBatcher` takes
  `MatrixType` + optional tint only, `src/plugins/models.h:532-559`).
- Memory discipline: procedural mesh builders and shared unit
  meshes so meshless boxes allocate no VBOs (6,301
  `GenMeshCube`+`UploadMesh` colliders cost ~800 MB / 35,451 VM
  regions; one shared tiled unit cube fixed it,
  `cartographer/docs/engineering/memory_audit_2026-11-28.md` §2.1;
  main has no mesh builders), CPU mesh/model data release with
  byte accounting after GPU upload (`cartographer/src/memory_arena.h:83-86`;
  main `model_library.h` has no drop path), font loading releasing
  per-glyph CPU images after atlas upload (~13.7 MB retained today,
  `cartographer/src/menu_systems.cpp:106-123`; main
  `font_helper.h` still returns fonts holding `glyphs[].image`),
  and large-buffer page return (mmap scratch for ≥256 KB
  temporaries + post-load heap trim, −120 MB measured;
  `cartographer/src/mmap_scratch.h`, `memory_trim.h`; main
  `memory/arena.h` frees back to malloc).
- Look/variant decision registry: discrete A–D levels with
  `CARTOGRAPHER_LOOK`-style env override, Settings persistence,
  generation counter, demo freeze to winning defaults, `@name@`
  path expansion and a packaging JSON dump
  (`cartographer/src/look_toggles.h:16-211`,
  `look_decisions.cpp`); main `tunable.h` is a typed-value registry
  with none of these, and the source rates this its cheapest
  upstream candidate.
- Unified wind field: one gust/spring response (4-harmonic damped
  spring, traveling fronts, eddies) feeding CPU props and GPU
  foliage, with a shared GLSL chunk so shaders stop duplicating
  the math (`cartographer/src/wind_field.h`); main has no wind
  plugin or shader chunk. Plus a textured billboard draw
  (`draw_billboard_pro` with source rect/origin/rotation) for
  glow/flame/badge quads in the 3D pass — `WorldLabel` projects
  text to screen space and does not cover this.
- E2E and build ergonomics: semantic click regions for
  custom-drawn UI (`register_click_region(name, bounds_fn,
  visible_fn)`; today one hand-written handler per widget, commit
  `25a8550a`), per-script durations and a slowest-tests report in
  the runner (146 tests currently timed by an external script;
  main `ScriptResult` has no duration field), and compile-time
  budget support (a shipped `pch.h` of std + core headers,
  forward-declaration headers for system registration, per-TU
  timing script; `-ftime-trace` shows template instantiation
  dominating TUs, `cartographer/docs/engineering/build_profiling_2026-11-27.md`).

Additions to tracked items:

- Window units and mode (extends min-size/centre/fit): own HiDPI
  units — literal-pixel sizing, per-OS unit conversion, fit,
  centre, min size, deferred resize — and an idempotent
  `set_window_mode(Windowed/Borderless/Fullscreen)` including
  sokol borderless. A literal 2560×1440 picker entry becomes
  3840×2160 through the Windows DPI multiply in main
  `window_manager.h:149-162`; the game bypasses it with a 167-line
  `window_resize.h` (commit `92b733b0`, Dec 2). Sokol's borderless
  toggle is still `@notimplemented` (`backends/sokol/backend.h:706-710`).
- `EndUIContextManager` should always clear `active_id` on mouse
  release: the `focus_id==ROOT/FAKE` early return
  (`src/plugins/ui/systems.h:695`) skips `set_active(ROOT)`, so on
  `grab_initial_focus=false` screens a state-changing click sticks
  forever; the game force-clears in menu/journal systems (commit
  `360d6126`). Fix per source: move the guard onto only the
  `focused_ids.contains` check.
- Mouse press edge should be read-only (PR #479, open): main
  `input_system.h:130,138` still keeps `static bool prev[8]`
  inside `is_mouse_button_pressed`, so a second caller the same
  frame gets false. Same defect class as prime_pressure's
  test-mode consuming presses below.
- Default logger (PR #480, open): implement `log_once_per`
  (empty stub at `logging.h:88-91`), runtime `set_log_level`, and
  backend log routing; the game replaces the logger wholesale
  and its frame recorder hijacks the trace callback to probe
  sample rate.
- `process::relaunch_self` (PR #486, open) for restart-to-apply;
  in-process level switch now covers real changes, settings/demo
  relaunch still hand-rolls `execv`.
- Level teardown (PR #369, open): scoped entities/caches plus
  unload/test-reset hook registration. The game's
  `teardown_world()` hand-lists ~20 cache clears at a frame
  boundary (`cartographer/src/level_teardown.cpp:57-96`); every
  new cache must remember to join the list — exactly the tracked
  ask's prediction.
- Render targets (PR #308, open): depth-only and depth/MRT
  attachment selection; shadow cascades hand-drop two unused
  2048×2048 colour attachments (−64 MB) via `glDrawBuffer(GL_NONE)`.
  Main `load_render_texture` always allocates colour+depth.
- Backend-neutral low-level draw layer: the raylib audit's
  `rl*` bucket (2,707 sites; `rlVertex3f` 64,
  `rlDrawRenderBatchActive` 48, matrix stack, GL state, batch
  control) is "the deepest gap and blocks backend swap first"
  (`raylib_afterhours_gaps.md:28`); the library itself still
  hand-rolls rlgl cleanup with `TODO(backend-agnostic)` in
  `models.h:261-268`. Includes Image pixel formats/operations
  (convert/resize/crop, grayscale/R16 sampling; main `image.h`
  is RGBA8-only) and backend-neutral math + primitive ray
  queries (`math3d.h` aliases raylib with a GLM TODO; PR #431
  covers scene queries, primitives are its foundation).
- Effects (PR #314, open): matrix/texture/int uniforms, vertex
  shaders and GLSL `#include` resolution; 224
  `GetShaderLocation` + 209 `SetShaderValue` sites, lighting/fog
  GLSL copied into 4–11 shader files. Main `Effect::set` covers
  float/vec2/vec3/colour only and `load()` resolves `.fs` only.
  Also: `SceneLights` should select nearest lights with flicker
  and support more than 4 point lights (game: 16 with per-frame
  selection, `cartographer/src/lighting_components.h`), and the
  directional `ShadowMap` pass (cascades, depth-only targets,
  instanced casters; blob half shipped, cascade half remains).
- `house_of_cards`: biased-hemisphere mapping (b=0.30,
  −17°…+90° for ground models), packed normal-depth atlas,
  per-instance cutout trim (−48% pine overdraw), multi-model
  atlas draws in one call (`cartographer/docs/engineering/octahedral_impostors_benchmark.md`;
  eye-position form shipped, the rest remains).
- `InstanceField` static baking (PR #358, open): upload-once
  per-chunk/model buffers, non-entity collision store, editor
  chunk rebuild (`2026-11-20-static-world-rendering.md` §1–2).
- `Heightfield` (PR #355, open): dequantize 8-bit heightmaps
  (quantization-bounded Laplacian, ±0.5 LSB clamp) and derive
  normals; the game decodes packed 16-bit heights because
  `GenMeshHeightmap` is 8-bit only.
- Water (PR #362, open): depth/wading queries (surface height +
  bed + depth for buoyancy/wading/audio/fish) and interactive
  surface state (ripple packets, Kelvin wakes, splash crowns;
  `cartographer/src/water_sim.h`, `swimming.cpp`).
- Closed captions should queue with channel merge, priority cap
  and directional hints (game: `sound_captions.h`, cap 8 sorted
  by priority; main ships a single name→text stamp only); surface
  material should drive a footstep profile (variant pool, pan
  alternation, pitch jitter; material id on ray hits is PR #431).
- `ModelLibrary` distance residency: bounds-only registration
  past 85 m, pin within 95 m (−240 MB valley); main ships
  `TextureRegistry` + glTF bounds, no residency pump. Memory
  budgets should include a cross-platform resident-memory E2E
  gate (`expect_memory_below`; main `process_metrics.h` is
  Apple-only, no memory gate exists).
- Frame recording should capture mixed audio and expose the
  device sample rate (game's recorder discovers rate by parsing
  trace-log text, `frame_recorder.h:202-209`); pseudo-locale
  exemption should travel with hand-drawn strings, not only imm
  components (`cartographer/src/loc.h:12-28`); incremental
  loading should include async image-decode prefetch with
  teardown drain (`image_prefetch.h`; main `IncrementalLoader`
  is synchronous).
- Backend remainders: texture update/readback on sokol is still
  `@notimplemented` stubs (raylib half shipped; see also Pixels
  below), `get_world_to_screen`'s two-argument form should
  default to content size not window size, `collision3d` (PR
  #431) should raycast without retaining CPU mesh data (analytic
  boxes / precomputed bounds — the memory-critical requirement),
  and gamepad constants are shipped-partial: backend-neutral
  `gamepad_buttons`/`gamepad_axes` exist (`key_codes.h:137-166`),
  but `input_system.h:56` still aliases raylib's `GamepadButton`
  and `name_for_button` switches on raylib constants.

### Mailboy — Web/Emscripten, plugins migration, direct raylib (`mailboy/afterhours_gaps.md`)

Filed December 2 while shipping itch.io WASM + desktop builds and
migrating UI/window/input onto plugins. Item numbers are the source
file's. Verified on main `0e9da886` where noted. New asks, biggest
first:

- Web shell audio/scroll (items 1–2): `tools/web/shell.html`
  unlocks WebAudio only on touch/click paths (its `keydown`
  listener handles F11/fullscreen only), so keyboard-only players
  get silent audio in Chrome/Safari; Space/Arrows scroll the host
  page in itch.io iframes. Fix in the shell: resume audio contexts
  on `keydown`/`pointerdown`/`touchstart`, `preventDefault` game
  keys non-passively, autofocus the canvas.
- `crash_handler.h` does not compile on real Emscripten (item 5,
  defect): it calls 0-arg `emscripten_get_callstack()`
  (`crash_handler.h:76,94`, matching only the `tests/web_sim` mock);
  real Emscripten requires `(flags, out, maxbytes)`. Any web game
  including `ah.h` fails to build; Mailboy carries a 0-arg overload
  shim. Fix the call and the mock together.
- Web persistence (items 7–8): `settings`/`files` write via
  `ofstream`+`fsync`+`rename`, which lands in volatile MEMFS on
  web; `clipboard::set_text` on the raylib backend never reaches
  `navigator.clipboard.writeText`. Needs an Emscripten
  `localStorage` storage backend keyed by app/file and an `EM_ASM`
  clipboard path.
- `tools/web.mk` ergonomics (items 3–4): Windows-only
  `EMSDK ?= F:/emsdk` defaults, 512 MB default initial memory
  (mobile-Safari OOM risk), always-on Asyncify (~30% wasm cost for
  callback-loop games), and the `HEAPF32`/no-memory-growth
  requirement documented only inside the makefile. Platform-neutral
  defaults, 64–128 MB default memory, `WEB_USE_ASYNCIFY` opt-out,
  and the HEAPF32 note in `src/graphics/web.h`.
- UI/input defects (items 6, 9–15, 23): `toast::schedule()` still
  creates `Toast` entities via `EntityHelper::createEntity()`
  (`toast.h:110,207`) while the render bridge resolves the UI
  collection, so toasts vanish under the default multi-collection
  setup (the plugin install path at `toast.h:435` already uses
  `ctx.collection`); `DisplayMode::Headless` segfaults if any
  system polls raylib input (no `is_headless()` guard in
  `input_system.h`); `setup_with_resolution()` /
  `add_singleton_components()` leave singletons unmerged (first-frame
  "query will miss N ents in temp"); `imm::div` with
  `with_texture` ignores parent `AlignItems::Center`;
  `InputCollector` emits at most one `ActionDone` per action per
  frame, so multi-key rolls cannot read a press count;
  `inputs_as_bits` calls `.value()` on `enum_index` unchecked
  (`systems.h:267`) and throws on non-UI action IDs;
  `BeginUIContextManager` stores `last_action` as a scalar
  (`systems.h:305`), so a key bound to both a UI and a game action
  overwrites the UI action and keyboard navigation silently dies
  (store a pressed bitset; same family as Cartographer's
  stale-`active_id` fix above); `graphics::begin_frame()/end_frame()`
  neither present nor poll events, and the inverse
  `begin_drawing()` stalls on hidden windows — needs one
  `present()` contract; `reduced_motion.h` needs `-lobjc` on
  macOS documented at the header.
- Vendoring (items 16, 26): `autolayout.h` and the imm headers
  `#include "fmt/format.h"` and settings/MCP include
  `<nlohmann/json.hpp>`, but `vendor/` bundles neither (magic_enum,
  stb, sokol, httplib only), so enabling UI/settings fails
  out of the box. Vendor `fmt` (or C++23 `<format>`); for JSON,
  landing PR #514 (yyjson) supersedes vendoring nlohmann — Mailboy's
  vendored nlohmann 3.12.0 is the stopgap. Item 17 (namespace
  split `ui` vs `ui::imm` for `ComponentConfig`/widget enums) is
  the same first-use friction: re-export with `using` aliases.
- Telemetry, UUID (items 24–25): telemetry needs POST over HTTPS
  with batching and an install id — the game ships an 885-line
  `src/plugins/game_telemetry.h` (provider/transport split, web
  `fetch` + desktop transports, 50-event batches, verified against
  its prod Worker) because main `telemetry.h` is GET-only http
  with no install id; promote the local plugin's split upstream.
  UUID generation (v4 install ids, monotonic v7 session ids)
  exists only as a UI call-site hash and a seedable gameplay RNG;
  Mailboy's `uuid_plugin.h` is written to copy upstream.
- Direct raylib (items 18–23): folded into the raylib wrap
  inventory below — 3D matrix stack + textured boxes
  (`rlPushMatrix`/`RL_QUADS` family), procedural `Image` baking +
  `set_texture_wrap`, 2D rotated/ring/triangle/polygon
  primitives, procedural PCM `Wave` + alias pooling, `open_url`.
  Mailboy's counts are in the inventory (233 direct calls).

### Pharmasea — migration audit G-M01…G-M11 (`pharmasea/afterhours_gaps.md`)

Found onboarding ten plugins (Nov 29). G-P1…G-P24 stand as
collected; these are the migration remainders. New defects:

- G-M08: `imm::dropdown` with empty options renders nothing (no
  disabled box/placeholder), leaving a layout gap (headless
  resolution list). G-M11: `imm::dropdown` closes itself on frame
  2 — the click sets focus to the tray, `EndUIContextManager`
  resets it the same frame, and the `was_open_last_frame` check
  (`imm_containers.h:224-225`) closes before any option can be
  clicked; the game replaced it with an overlay button list.
  Same focus-lifecycle family as Cartographer's stale-`active_id`
  item above.
- G-M10: `ScopedCollection` callback hazard — game callbacks
  inside `if (imm::button(...))` run with the UI collection as
  default, so `delete_all_entities()` there deletes UI
  singletons and crashes `RunAutoLayout`. Needs a deferred-action
  contract or scope guard (PR #249's post-build phase is adjacent;
  this is the collection-scoping half).
- G-M07: explicit-rect imm integration — absolute/SVG-positioned
  screens must wrap every widget in
  `with_absolute_position`+`with_size(pixels(...))` and force
  `ctx.has_interacted = true` or the initial focus ring stays
  hidden under `HighlightMode::Split`; G-M09: `with_alignment(Left)`
  on fixed-size divs does not reliably flush-left without padding
  overrides (adjacent to PR #283's div-label alignment).

Additions to tracked items: G-M01 `model_library` still lacks a
model/glTF loader, lazy registration and fallback-cube handling
(cannot replace the game's loader; extends the residency update
above); G-M02 `trigger_volume` lacks linear dwell accumulation,
cooldown, `GateTriggerWhileOccupied` latch and serializable
validation state (G-P20 remainder); G-M03 `pathfinding`
specializes `std::hash<Vector2Type>` at global scope and
`CanPathfind` has no `zpp::bits` serialization (G-P13 remainder);
G-M04 `intro_sequence` steps advance by fixed durations only —
needs a completion predicate for animation-driven splash scenes
(G-P7 remainder); G-M05 `input_system::window_to_content()`
divides by DPI unconditionally, halving the window and doubling
mouse coords when `hidpi=false` on Retina (guard on
render-vs-screen size; same HiDPI-units family as Cartographer);
G-M06 keybind-capture widget (press-any-key/button with icon
display) is the G-P16 remap-widget remainder — settings main
screen migrated, rebind popup stays legacy.

### Direct raylib calls — wrap inventory (`docs/RAYLIB_WRAP_INVENTORY.md`)

292 distinct raylib functions called directly from consumer code,
5,419 call sites (excluding vendor/build/worktrees), mapped
against main `0e9da886`: 138 functions missing any public wrapper
(2,097 calls), 84 partial (1,805), 70 wrapped-but-bypassed
(1,517, adoption debt). Cartographer dominates (2,950 calls);
sokol apps correctly show zero. Packages, biggest first:

- Public raw-draw 2D shapes + texture draws (1,108 calls, 14
  projects): `DrawLineEx` 323, `DrawRectangle*` 292,
  `DrawCircle*` 211, `DrawTexturePro` 87. `drawing_helpers.h`
  covers rounded rects + text only; ship `drawing::` free
  functions over the backend helpers, incl. scoped scissor.
- Shader uniforms — finish `Effect` (693 calls): tracked above
  (PR #314); inventory adds the bypass scale
  (`GetShaderLocation` 348 + `SetShaderValue` 303).
- Texture + render-target RAII (584 calls): `SetTextureFilter`
  103 has only a render-texture equivalent; no RAII
  Texture/RenderTarget (PR #308 vehicle).
- CPU image API (536 calls): `UnloadImage` 189 alone; tracked
  above as pixel formats/operations — inventory proves the
  demand is manipulation + RAII, not decode.
- 3D view/primitives/mesh builder/rays (407 calls):
  `drawing_helpers_3d.h` is empty; tracked above via
  Cartographer (mesh builders, billboards, ray queries).
- Collision shape queries (110 calls): `CheckCollisionPointRec`
  92 with no public helper; small header, #431 needs the 3D half.
- Audio lifecycle + streams (157 calls): device init/close/ready
  consumer-managed; raw `AudioStream` callbacks unwrapped
  (Voice_ah/Mailboy synthesis).
- Window/monitor/DPI queries (27 calls), scoped blend guard
  (26), files raw-data/drop/callbacks (43), font atlas/codepoints
  (59): tracked above via Cartographer/Mailboy; inventory gives
  the cross-project counts.

Adoption debt (wrapped, migrate consumers): `DrawTextEx` 151,
`ClearBackground` 116, `DrawRectangleRounded` 169,
`MeasureTextEx` 59, window/input/model basics — full table with
the afterhours equivalent per function is in the inventory file.

### Kart-afterhours — E2E defects and typed params (`kart-afterhours/docs/afterhours_gaps.md`)

The six E2E items below are already in the kart snapshot
(`docs/afterhours_gaps/kart-afterhours.md:21-167`) but absent from
this body; all six defects reconfirmed on main `0e9da886`.

- The script parser should deliver `expect_slider`'s documented
  optional tolerance to its handler: the handler reads `pos[2]`
  (`ui_commands.h:1000`) but the two-arg parse truncates it, so
  `expect_slider max_speed 0.5 0.5` timed out at 0.4737.
- `select_dropdown` should select the named option or fail: the
  handler never reads `pos[1]`, clicks the tray centre and
  consumes, so scripts pass believing they selected
  (`ui_commands.h:870-896`). Tray names `dropdown_opt_{i}` carry
  no dropdown identity.
- `expect_no_text` should pass on a rendered screen with zero
  labels: the handler retries while the registry is empty
  (`command_handlers.h:746-775`), but a fresh empty render is
  definitive absence; Kart dropped a `select map` assertion to
  a 30-frame timeout.
- Capture should record `draw_texture_pro` so `expect_drawn`
  can see sprites: text/rectangle/circle/line/texture_quad
  record, `draw_texture_pro` (raylib `:788`, sokol `:1630`)
  records nothing, and the sprite path funnels through it.
- Composite widgets should derive default debug names from
  their label before clearing it: slider/checkbox/dropdown
  clear the label then fall back to `slider`/`checkbox_row`/
  empty, so name commands fail without per-instance
  `with_debug_name` boilerplate (Kart sets it on every control).
- `drag` should hold the button while moving, like `drag_to`:
  `HandleDragCommand` (`command_handlers.h:398-412`) clicks
  (auto-release) then moves in the same invocation, so no held
  move is ever delivered; the two same-argument commands differ
  silently.
- `TranslatableString` params should retain types so numeric
  format specs in translations work: `set_param<T>` stringifies
  at set time (`translation.h:72-74`), so `{:.1f}` in a
  translation always throws and renders raw braces; Kart
  pre-formats to one decimal and loses translator precision
  control (commit `dcbb5a8`).
- Build-time hover should answer with the current pointer, not
  last frame's hot: `is_hot` resolves post-build
  (`context.h:283`), so hover previews lag a frame or consumers
  hand-roll rect checks (Kart map preview, `ui_systems.cpp:2043`).

Additions to tracked items: E2E registration should warn or opt
out when a built-in handler shadows a consumer System handler —
the `register_command` path now warns and
`register_before_builtins` exists, but struct System handlers
still consume silently (Kart deleted its `disable_animations`
duplicate and delegated to `animation::is_instant`). Library
headers should not invoke consumer-redefinable macro names like
`log_error` in brace-less ifs: Kart's asserting `log_error`
macro detonated inside a library brace-less if; the tracked
statement-safe-macro remedy is documentation-side, the
library-side qualified/no-collision spelling remains.

### Floatinghotel — November 20–27 (`floatinghotel/docs/afterhours-gaps.md`)

The five items marked snapshot-new are in
`docs/afterhours_gaps/floatinghotel.md` but absent from this
body. New asks:

- Menu items should support destructive styling, per-item
  debug names, custom row renderers, and shared dismissal
  integration: main `MenuItem` has label/shortcut/separator/
  disabled/mark/checked only, and `dismiss_menu` is per-menu,
  so the app menu bar and context renderer stay app-owned.
- E2E click commands should offer first-match / nth-match
  modes for repeated labels (snapshot-new): `resolve_ui_single`
  fails on any ambiguity, so the app keeps a
  `HandleLayoutClick` that clicks the first visible match.
- `children()`-sized wrapping containers should size siblings
  by wrapped height in the same layout pass (snapshot-new): the
  parent captures the child's extent before positioning, so a
  second wrapped line paints over the next sibling (Quick Open
  chips workaround: fixed height, no wrap).
- Virtualized lists should support a bordered, clipped
  container over a row range (snapshot-new): a diff file card
  is dozens of culled sibling rows with no container entity
  carrying border/clip, so the app paints an absolute overlay
  that overdraws edge glyphs and cannot clip to corner radius.
- Layout overflow warnings should suppress unresolved
  zero-size parents (snapshot-new): first frames flood
  "extends outside parent bounds parent_size=[0.0,32.0]" for
  `children()`-sized parents still 0 on the measuring pass.
- A subprocess runner with owner-thread pumped line events:
  this app hand-rolls three spawn/pipe/reap patterns (ACP
  JSON-RPC client 978 lines, LSP pattern, git subprocess);
  main has no process plugin.

Additions to tracked items:

- Deferred native presentation (PR #330, open): start hidden,
  present when ready; the app still owns AppKit swizzles and a
  60 Hz startup draw timer (`floatinghotel/src/sokol_impl.mm`)
  gating ordering/activation. Same PR as prime_pressure's
  hidden-window ask below.
- `jobs::Pool` v2 semantics: pollable future-shaped results,
  exceptions, caller rejected values, non-cancellable jobs,
  shutdown draining accepted work instead of stop-requesting
  it; plus a latest-wins pollable slot (keyed, generation
  stamped, cancel-previous, confirm-when-ready queueing) for
  picker/search filtering (`floatinghotel/src/util/async_slot.h`).
  The pool shipped (#78); the semantics did not.
- `file_watcher` coalesced recursive backend (FSEvents-class):
  main watches every regular file + directory with an
  `O_EVTONLY` FD per path — FD exhaustion on large repos; the
  app keeps one FSEvents stream over repo + Git common dir.
- `ByteCache` cost should receive key+value and account
  externally retained entries without duplicating keys: main
  charges value-only cost and copies the key into both node
  and index; duplicate key ownership evicted the app's own
  wrap results at p99 203 ms.
- Tree widget (extends the tracked row-renderer ask):
  virtualize rows and expose external semantic focus identity,
  keyboard/type-to-select control and a reveal contract; main
  recursively builds every expanded node with internally owned
  state.
- Active divider drags should retain pointer capture through
  clamps and external-ownership frames: a 1 px divider replacing
  a 16 px splitter fails the top-clamp reversal test (drag to
  y=0, back to y=20, stays at min); the exact clearing path is
  unverified.
- `storage::Codec` should accept legacy unversioned input via
  a decode hook supplying `found_version` + payload: main
  `decode()` requires the `afterhours-storage-codec/1` magic,
  so adopting it for versioned-JSON review/settings files
  would be flag-day.
- E2E text matching should join 3+ adjacent labels on a line,
  not only consecutive pairs (`visible_text.h` pair loop;
  status+name+path rows and breadcrumb chains still fail).
- Textures should have a safe retirement path for handles
  still referenced by retained entities; sokol frame pacing
  should honour `target_fps` without dropping per-callback
  updates (main gates the whole frame callback; the app's
  `FramePacer` runs updates every callback and gates draws).
- Color emoji via fallback faces: grapheme segmentation and
  per-face fallback runs shipped, but no color-bitmap emoji
  face loads on either backend (flags/family emoji show
  missing-glyph boxes in the bundled mono).
- Menus, popovers and modals should share one dismissal stack
  with ordered Escape/outside handling and focus return; main
  has per-widget dismissal only.
- `KeyChord` display labels are shipped-partial:
  `format_binding()` formats `Ctrl+Shift+…` publicly
  (`input_prompts.h:72-85`); the remainder is platform glyphs
  (Cmd/⌘, modifier order/naming) so menus, shortcut sheets and
  palettes render from the mapping instead of hand strings
  (the app's sheet drifted missing 9 bindings).
- Click streaks should be press-time and keyed by semantic
  target identity: shipped `is_double_click` is release-time
  and entity-based, `input::MultiClick` is position-slop only;
  navigation treats same document/location as repeated across
  rebuilt entities.
- Scroll content measurement and anchoring should skip
  absolute children (main `measure_scroll_content` includes
  absolutes in first/last; opening Options scrolled the
  summary away); logical scroll anchors should resolve after
  the matching layout generation with applied/unavailable/
  cancelled results (PR #271, open; keyed anchoring shipped,
  cross-document anchors and generation ack remain); sticky
  pinned section headers (PR #272, open); read-only selection
  over a virtualized text source with stable positions
  (per-label selection shipped; document source positions,
  bounded range reads and edge autoscroll remain).
- Focus return should resolve semantic targets across rebuilt
  controls and closed scopes (PR #381, open; handle/proxy
  restore shipped, host semantic resolver + per-screen focus
  memory remain — Puzzle's deferred per-screen last-focused
  restore is the second consumer).
- Text normalization should stream-decode with encoding
  detection, malformed status and partial-unit retention
  (UTF-16, BOM precedence, NUL/binary identification; main
  `sanitize_utf8` is whole-string only); text-layout caches
  should accept typed/identity keys and stateful chunk
  transforms without formatting allocations (PR #292, open;
  text+language keys gave wrong colours after multiline
  comment/string prefixes).
- E2E isolated storage scope redirecting config + save + temp
  together (main `set_path_override` is single-path; a probe
  isolated only config and fixture records reached the
  ordinary save root); UI actions that replace rendered models
  should run in a supported post-build phase (PR #249, open);
  tab strips should shrink, scroll and reveal overflowing
  tabs with close/custom tab content (main `tab_container`
  is equal-expand only); the toast queue should cap the
  visible stack, not expire queued toasts, and persist
  warning severities (main expires every toast by elapsed
  regardless of visibility).
- Hover styling should apply within composite rows and warn
  on non-hoverable hover-styled containers: hover fill is
  gated on exact-entity `is_hot`, so a hover-styled div around
  a transparent button never highlights (fix was row-as-
  button); Kart's hand-rolled preview rect checks are the same
  family. ECS query temp-miss diagnostics should identify
  origin and filters in release builds too (main includes
  file:line:function only under `AFTER_HOURS_DEBUG`, filters
  never — see prime_pressure's temp-entity ask below).

### Armchair Coach / Puzzle — November 27 onboarding (`armchair_coach/puzzle/afterhours_gaps.md`, `armchair_coach/puzzle/todo.md`)

New asks:

- Component ID exhaustion should fail loudly instead of
  aliasing the last component ID: on exhaustion main logs then
  returns `max_num_components-1` (`base_component.h:22-29`),
  silently aliasing the previous type's storage; the 256
  budget shipped, the aliasing converts a loud crash into
  silent corruption.
- Component IDs should be stable across hot-reloaded images:
  IDs are an order-dependent counter, so the game primes an
  append-only component list at boot, fails the build on a
  missing type, and turns a changed set into a relaunch
  (`armchair_coach/puzzle/src/hot_component_ids.h`); main has
  no stable-ID anchoring or prime/probe guard.
- `draw_rectangle_rounded` should default to all corners:
  the default empty corner mask silently draws square
  (backends reset the mask; `_px` helpers pass `set()`), a
  footgun for direct callers.
- An accessibility post-process plugin shipping colorblind
  simulation (protanopia/deuteranopia/tritanopia) + high
  contrast over the render texture, like `blur.fs`; the game
  hand-rolls it (`src/accessibility.h`) and deferred the
  plugin on `Effect::set(int)`.
- A 2D canvas pan/zoom camera controller plugin (cursor-
  anchored smooth zoom, drag pan, pinch, fit-to-bounds,
  world↔screen); main `camera.h` wraps `Camera2D` setters
  only.

Additions to tracked items: headless Windows GL should
actually initialize — `headless_gl_windows.h` exists but
`init()` still returns false, so the central closure is
compile-only and Windows headless test runs remain impossible.
Rect algebra should offer a fluent `Rect` value type
(`bounds.pad(10).cut_top(22)`) alongside the shipped free
functions; the game keeps its own `::rect::Rect` (613 uses).
`effects::Effect` should accept int uniforms with backend-
agnostic uniform-type constants (PR #314; `cbMode`/
`highContrast` still need the raylib constant). The CPU
`Image` API should draw text into an Image (test-card
rectangles shipped; title-mask rasterization is still raw
raylib). Animated GIF capture/export as a plugin over
`RGBACapture` (reopens the earlier "application-owned" call;
deferred on the bundled encoder). `SoundLibrary` variant-pool
discovery (`<name>_NN.wav`, `resources/sfx/<slot>/`) with
round-robin across distinct files (main round-robins same-clip
aliases only). Anchored one-shot tutorial tips: reusable
state (progression, dismiss-on-action, persisted seen IDs)
with game-side rendering.

### WM_afterhours and the library — pass-2 remakes, motion catalog (`wm_afterhours/docs/MOTION_RECIPE_CATALOG.md`, `wm_afterhours/todo.md`)

New asks (166-screen sweep; counts are screen files):

- Uniform min-scale design-space sizing units for letterboxed
  imm screens: `design_px`/design sizes resolving by uniform
  letterbox scale plus an optional stage helper. Main
  `w1280`/`h720` per-axis helpers outgrow parents at 4:3 and
  non-pixel dims snap to the 4 px grid (850→852), so ~140
  screens repeat a `pixels(v*s)` preamble and 73 files carry
  the scale boilerplate; `begin_screen` is adopted by 1 of 166
  screens.
- `ElementResult` should be storable: it holds an `Entity&`
  (`element_result.h:17`), so chips are unrolled instead of
  looped because results cannot live in a vector/array.
- Divs/containers should expose pointer press/click queries
  (`clicked()`/`pressed_inside()` or a hit-test honouring
  render layer, modal gates and clips, plus a non-consuming
  variant for inspectors): `div()`'s bool means exists, and
  the ThemeBuilder inspector hand-tests mouse + rects,
  bypassing layers and gates.
- Popover should own anchor-toggle press suppression:
  `popover()` takes an anchor rect, not an anchor entity, so
  re-clicking the anchor dismisses then reopens; WM hand-
  tracks press-began-while-open.
- Motion core: cubic-bezier/strong easings, per-keyframe
  easing, velocity handoff (`from(v, vel)`), finite repeats,
  pause/seek, perceptual durations, named springs, `dt`
  clamping, OnDemand frame requests. Main `Timeline.curve` is
  a bare function pointer, `Key{t,v}` has no easing, `begin()`
  zeroes velocity, `repeat` is bool-only; TransitionsLab
  hand-writes every preset value.
- `ui_motion` FLIP layout animation, shared-element
  transitions and non-uniform transform props (`scale_x`,
  skew, rotate, clip-inset): accordion/card-resize/tab-pill
  motion is hand-driven through float tracks into `with_size`
  today; presence/`on_exit` overlaps PR #243.
- Widget motion presence: toast enter/exit + swipe-dismiss +
  stack glide, modal presence transforms/drag-to-close,
  menu/popover anchor-origin enter, tab sliding indicator as
  one track, checkbox `draw_partial`, grab tracks, progress
  value-motion + indeterminate, skeleton primitive,
  `hold_button`, press scale/colour, travelling focus-ring
  spring, 44 px `hit_outset` targets, drag release/source
  rects (shimmer #336 covers the band only).
- Text/input: em tracking, tabular numbers, codepoint
  max-length builder (`max_length` is byte-count, `mask_char`
  is `optional<char>` and cannot store `•`), slider
  Pg/Home/End keys, CJK/Thai break opportunities, text-unit
  motion modes. Single-line caret-follow horizontal scroll
  shipped (`scroll_offset_x`); the remainder is `text_area`
  wrap-off horizontal scroll.
- Digit-reel/odometer primitive (WM keeps a 79-line
  `rolling_number` plugin; scores/money/timers re-roll it),
  hover propagation to a group/siblings with its own release
  spring, pointer-tilt helper (follow/back timelines + glare
  over `draw_quad`), dot-matrix loader patterns
  (Scan/Twinkle/Orbit/Pulse over a dot grid).
- `texture_manager` padded atlas frame tables with named
  frame metadata (main has fixed-grid `idx_to_sprite_frame`
  only; WM keeps `src/plugins/artwork`), a font registry with
  codepoint packs and deterministic mock-font fixtures
  (main `font_catalog.h` is an installed-font list), E2E
  registry screen-navigation commands
  (open/next/prev/goto/validate; main registers only
  `expect_screen_luma`), a settings foreign-file
  identity/schema guard hook (pointing an app at another
  app's settings file silently overwrites it today), a
  `tree_view` filesystem data-source adapter, a Cmd+F find
  affordance with `hidden=until-found` fold reveal
  (beforematch semantics), PlayStation and macOS super-key
  input-prompt icons (main prompts are Xbox-only), and Vulkan
  backend completion (Windows runtime verification, windowed
  capture or fail-loud stub, Linux, Windows CI descriptor-
  buffer check, real SPIR-V blur, `vulkan-1.def` regeneration
  procedure; phases 0–5 shipped).

Additions to tracked items (F-table remainders and library
todo items): F1 word-art — gradient text fill and label skew
with transformed bounds (stroke/shadow/glow shipped #472);
F2 subtree transforms — skew/perspective inheritance and
transform-aware `on_draw` (rotation #474 and `DrawContext`
shipped; KirbyOptions hand-rotates points with cos/sin
constants; 97 files use `with_on_draw_fg` as the escape
hatch); F3 quad/chamfer/clip-path surfaces (PR #306, open);
F4 element shader effects (PR #314; `with_shader` shipped, no
element-level uniform/progress/clip-mask config); F5
multi-stop gradient backgrounds in `ComponentConfig` (PR
#256, open; WM layers 8 strips in `GradientBackground.h`);
F6 drag-and-drop composite helper and tab-strip drag model
(drag-group reorder/pointer ownership shipped; press-
threshold ghost/tilt/spring-home/settle and tab drag-out
remain; DockWorkspace tab drag is ~300 lines of manual
hit-testing); F7 layout QA geometry API — bounds,
parent-overflow, overlap, off-screen queries (PR #259
`rect_now()` adjacent; WM's overlap audit missed 45 controls
under the launcher/HUD); F8 example-harness safe areas —
reserved chrome rects screens clamp against (13 files still
reference y=656); F9 vector icon/gauge primitives — arc,
ring-sector, semicircular gauge (sound arcs faked with line
segments, raw `raylib::DrawRing` in three screens). Plus:
the notification badge primitive (WM's frozen two-div
workaround stands), the default logger (PR #480; WM's
`log_runtime.h` shim and quiet mode depend on parity), tab
order by visual position + focus groups (tree+scopes shipped
#176), exit retention/stagger/value-change triggers (PR
#243), retained layout/dirty-subtree relayout (PRs #267/#271),
promoting the Trellis dockable workspace from WM's local
plugin (canonical in WM PR #41), per-screen screenshot-
baseline tolerance overrides (global tolerant diff #390
shipped), OS integration remainders — `os::appearance()`
shipped macOS-only, so Windows/Linux appearance +
reduced-motion, reduce-transparency/contrast, global hotkeys,
focus lifecycle and zero-cost `warn_once` remain — vignette/
edge-darkening (shipped-partial: `draw_radial_glow` #472
covers radial glow; true vignette and raw-draw radial fill
remain), natural scroll (shipped-partial: `invert_scroll`
field exists with no config/Theme builder), scroll momentum
(shipped-partial: eased scroll landed; momentum velocity,
rubber-band, chaining, Pg/Home/End, `glide_to`, viewport
hooks remain), slider knob compression in narrow tracks
(D32), subtree hover/hit-test propagation policy (D25), drag
overlay deep-clone of the dragged subtree (main copies flat
`HasLabel`/`HasColor` only), and the mouse press-edge fix
(PR #479, shared with Cartographer above).

### Prime Pressure, MyNameChef, Tetr, Voice_ah, Endless Dance Chaos (`prime_pressure/src/`, `MyNameChef/src/`, `tetr-afterhours/src/`, `voice_ah/src/`, `endless-dance-chaos/src/`)

New asks:

- `EntityQuery` should see entities created earlier in the
  same system pass (new extension of the tracked query-miss
  diagnostic): main `QueryOptions{force_merge=false}` scans
  only merged entities and logs "query will miss N ents in
  temp" (`entity_query.h:650-756`), so prime_pressure spawns
  at most one order per frame (`SpawnConveyorItemsSystem.h:56-82`)
  and MyNameChef sprinkles `force_merge=true` at 263 sites.
  Ask: include temp entities (or auto-merge when not
  iterating), a deferred-spawn helper, and downgrade the miss
  diagnostic to `log_warn` (prime's asserting `log_error`
  macro turns it into an abort).
- Test-mode key/mouse press queries should be frame
  snapshots, not consuming queue reads: `is_key_pressed`
  pops the queue front (`test_input.h:252-266`), so the game
  loop's ESC check stole the press the order-selection system
  needed and number keys were selectable only in slot 0.
  Hardware semantics are every-poller-sees-it; chars stay a
  queue. (The mouse injector half is already snapshot-like;
  the remainder is prime/chef wrapper parity.)
- Using the seeded `RandomEngine` should not require a
  build-wide ODR-sensitive macro: `AFTER_HOURS_ENABLE_RANDOM`
  flips core template bodies process-wide, so adopting a
  seeded RNG breaks if any TU misses the flag; the engine
  itself needs no gating.
- Tags should support exclusive enum groups synced from a
  state enum (exactly one tag on): prime mirrors one
  `OrderState` into three parallel tag enums, two mapping
  switches and 22 individual `disableTag` calls; main's tag
  API is single-tag only.
- Timeline-only animation presets (`shake`/`spin`/`pulse`)
  should be includable without the UI motion headers: tetr
  duplicates `presets::shake()`'s keys because
  `basic_presets.h` drags in `ui_motion.h`.
- A public UTF-8 codepoint iterator (decode + byte offsets +
  maximal-subpart invalid policy) outside the UI
  `text_units` detail: voice_ah hand-rolls a decoder that
  does not reject overlong forms or surrogates.
- The MCP plugin should ship default screenshot, UI-tree and
  input wiring: `MCPConfig` callbacks all default to
  `nullptr`, so endless hand-wires injector state and its
  UI-tree tool returns a stub.

Additions to tracked items: one bootstrap registering systems
for both game and test harness (PR #356, open) — prime
registers its full system list twice and `run_test` drifted
(missing tag-management systems until new tests exposed it);
template/webhelper/break-ross evidence below folds into the
same PR. `Config` should name a hidden-window/headless-render
mode instead of raw raylib flags (PR #330; prime hand-plumbs
`--headless` through `FLAG_WINDOW_HIDDEN`, MyNameChef encodes
it as two bools). Tests should get in-memory frame capture
with pixel assertions (rect diff, colour counts, logical
coords) and fail loudly when rendering is off (PR #308 is
the backend half; MyNameChef's 278-line `visual_capture.h`
plus a separate render pass avoid vacuous passes). The input
collector should offer per-action repeat (delay + rate) and
enum repeat/held-set queries: tetr still defines four
`RepeatGate`s because `inputs_pressed_repeat` comes from OS
key repeat and gamepad buttons never repeat through it. Public
headers should compile clean under `-Wshadow` and
`-Wfloat-conversion` with a CI TU at `-Werror` (new sites:
`track.h:219` `on_step` shadows `Track::step`,
`drawing_helpers.h:604` float→int; tetr carries pragma
scaffolding, prime/chef build with the same flags). External
threads should post into the ECS through a thread-safe inbox:
MyNameChef's httplib handlers `createEntity()` under a
producer-only mutex while `merge_entity_arrays` iterates the
same vector unsynchronized — a data race; `jobs::Pool` is
outbound-only and thread affinity is undocumented. Saves
need a checked binary codec (endian-stable reader/writer +
envelope) and settings need library-owned application
(resolution/fullscreen/volumes): endless's 919-line binary
codec trusts length prefixes and writes non-atomically;
prime/chef hand-write JSON codecs (chef's is a near-identical
copy) that reject the whole file on a missing key. Sounds
should support scheduled/delayed playback and a
playback-position query: voice_ah bakes a reply into the
first line's buffer at 1.6 s with hard clipping because
`PlaySoundRequest` has no delay/offset and Sounds have no
time-played query. Bit-stable RNG shipped (#187; prime
verified identical generated orders) — remainder: `get_sign`/
`get_vec` (and decide `get_string`) plus the `RandomEngine`
name collision, so endless can delete its pcg32 engine. A 3D
orthographic/iso camera helper should own zoom, yaw steps,
world/screen mapping and grid picking (PR #420 adjacent;
endless hand-rolls a 323-line RCT-style camera plus 2:1
diamond projection to avoid ortho/Retina unprojection issues).

### Quiet recheck — Wordproc, Pixels, Break-ross, Pong, Template, Webhelper, Pumpkin, afterhours-online, Hanabi (`wordproc/docs/afterhours-feature-requests.md`, `pixels/src/`, `break-ross/afterhours_betterment.md`, `pumpkin-beachball/docs/afterhours-online-gaps.md`)

No project in this group moved since 2026-11-20; the value is
main-side reclassification plus Wordproc's feature-requests
file, which the WM snapshots never captured (the snapshot
mirrors only its 27-line gaps file). New asks:

- `capture_frame` should queue or refuse mid-frame instead
  of deadlocking on Metal: called before `end_drawing` it
  hangs forever in `metal_copy_to_shared`'s
  `waitUntilCompleted`; main `capture_frame` forwards with no
  in-frame guard and sokol's `metal_capture_frame` never
  checks `g_pass_active` (Wordproc keeps a deferred-screenshot
  workaround at four call sites).
- Sokol `make_sampler_for_filter` should honour
  `TEXTURE_FILTER_POINT` (NEAREST min/mag): it sets LINEAR
  unconditionally (`drawing_helpers.h:1821-1832`) while
  `set_render_texture_filter` does point correctly, so
  Pixels hand-builds an `sg_sampler` to keep its field sharp
  when zoomed.
- Text-input focused border should be themeable instead of
  hardcoded accent 2 px (`text_area.h:315`,
  `text_input/component.h:328-331`): Wordproc hacks
  `theme.accent=black` and still gets solid, not Win95
  sunken+dotted; Hanabi draws its own focus edge.
- Layout should warn when margins consume a child's computed
  size instead of silently clamping to zero: absolute+margin
  now warns, but the percent-child re-resolve clamps with
  `fmax(0, …)` and no `warn_once`, and zero-size detection is
  opt-in only (Break-ross items 21/22/24).
- `TextSpan` should carry underline/italic/strikethrough/
  super-subscript decorations: spans carry colour+weight
  only, so Wordproc's document canvas stays custom (~280
  lines); the source itself rates doc-canvas rich text
  domain-specific, hence low.

Additions to tracked items: access-key underlines/mnemonics
(PR #291, open; Wordproc draws none despite Win95 requiring
them); exact-modifier chord matching or a specificity rule
(main matches by subset, so Ctrl+Z and Ctrl+Shift+Z both
fire; Wordproc keeps its own exact matcher); a streaming
atomic writer for bounded-memory exports (atomic half
shipped; `write_string_atomic` is `string_view`-only);
scrollbar styling covering track, bevel, arrow buttons and
theme defaults (thumb/gutter shipped; Wordproc still draws
its document scrollbar manually); hover bevel/border config
(`with_custom_hover_bg` shipped, fill only); sokol streaming
texture updates — stream-usage creation + `update_texture_rgba`,
ideally sub-rect (Pixels hand-rolls `sg_update_image` full
uploads; same stub family as Cartographer's sokol readback);
a sokol audio device instead of silent stubs (warn shipped
#182; Pixels compiles `PIXELS_NO_AUDIO` and ships silent);
standard `Transform`/`HasVelocity` components (Pong's
second-consumer condition now met three times — Pong,
Break-ross, Webhelper; Pong's prev/swept-rect requirement
must be kept; PR #304 adjacent); input-collector/action
helpers replacing per-game `get_input_collector` boilerplate
(Pong ~8 lines ×2 systems, template ~50 lines); `game::run`/
a shipped starter replacing copied headless+windowed+E2E
loops (PR #356; template's 197-line `game_loop.cpp` duplicates
loops main already ships, Webhelper copies the present-flip,
Break-ross carries a pre-library test-input queue); raw-draw
helpers — list menu (PR #253), text-field state, fitted
text — for non-UI-system games (Break-ross's shop hand-rolls
button rects and hit-testing in render); `physics2d`
steering/juice/swept-ellipse helpers (PR #304; Pumpkin V–Z);
the afterhours-online session layer (ECS adapter decision,
snapshot pacing, typed codec, handshake/RTT/endpoint/connect
helpers — online HEAD still has no `plugin.h`/`ecs.h`,
`SnapshotBuffer`, `RateGate` or `TypedCodec`); GNS listen
should reject a second bind on Windows by tracking bound
ports (registry keys by listen-socket handle, so
`SO_REUSEADDR` double-bind races packets; the library-owned
tracker never recorded OG-16); an idle pre-match client
disconnect should not terminate the process (OG-17, Windows,
reproduced twice, no stack yet); disabled labels should take
an explicit disabled colour instead of hardcoded
`darken(0.5)` (Hanabi patch 266, the one dormant patch still
unlanded; backgrounds already use `Theme::disabled_variant`);
multi-process E2E runner, typed E2E args and lightweight
settings (runner shipped #191; Pumpkin's spawn/free-port/
`wait_for_log` orchestration, `arg_int`/`require_state`
accessors and string settings remain); and the RNG/save-codec
story absorbing Pixels' splitmix64 stream and plain-text
versioned save (duplicated-helper evidence, low alone).

### Deliberate non-filings

- Pharmasea's `[ADAPTER]`/`[VERIFY]` work (threading, seed,
  handshake, codec, save proof) and its game-side items
  (recipes, customer policy, economy, packets) stay unfiled,
  as in the second collection; only its G-M01…G-M11 library
  remainders above are filed.
- autohike is not filed: its afterhours C++ scaffold was
  removed in the Vite/React transition, so it has no
  afterhours surface at HEAD.
- Game/content work excluded by the scanners: Floatinghotel's
  last-menu-item click, Kart's dropdown null deref and
  `vec_rand_in_box`, Floatinghotel's unattributed small-window
  shrink, WM remake content research and scene art, Kart's
  CJK-headless guard (adoption unverified), and prime/chef's
  vendored-fmt patch (consumer-vendored fmt 8.0.1, not a
  library gap).
- Pong's input mapping DSL stays unfiled by its own bar
  (15-line table); only the collector/action helpers above
  are asked for.
- Wordproc's document-canvas rich text beyond span
  decorations is rated domain-specific by its own file and
  is not filed as a widget ask.
- The second collection's "GIF encoding remains
  application-owned" call is explicitly reopened above as a
  plugin ask (Puzzle todo #4), not silently restated.
- Stranded branches `gap/e2e-gamepad`, `gap/wrap-hard-breaks`
  and `gap/jobs` need no rebase: all three are deleted and
  their content is on main (#174/#175/#78).

## Collected from sibling projects, 2026-11-20 (second collection)

Same rules as the 2026-10-26 collection: one line each, full writeups stay
in the source file, as-reported and not all re-verified. New this round:
Cartographer's November 2026 audits, Pharmasea, Pumpkin Beachball and
Voice_ah. `cartographer-rf-footsteps/` and `cartographer-rf-swim-sound/`
hold byte-identical copies of Cartographer's file, so they are not
collected twice. Re-checked with no new library asks: Hanabi (file dated
2026-09-30, already collected above), Endless Dance Chaos, Mailboy,
MyNameChef, Pong and Floatinghotel. Kart's file (re-triaged 2026-08-29)
is now stale the other way: `--screenshot-dir`, `--e2e-speed`,
`opacity_pct` alpha scaling, dim-aware gap resolution, absolute-x
resolution and `apply_overrides` forwarding all check out as fixed in
the current vendored tree, so they stay omitted; its still-open items
are the Kart section above.

### Cartographer — November 2026 update (`cartographer/docs/AFTERHOURS_GAPS.md`)

Shipped since the section above was written, per the source file:
shared E2E command packs (`register_shared_handlers`), `click_label`,
`expect_focus` / `expect_hovered`, the `mouse_down` press-edge fix,
`wait_until`, the `SystemBase::should_run` const-overload forward,
`set_default_font`, `Frustum` from a view-projection matrix, `Lod`
squared-distance update, platform text-edit commands for hand-drawn
fields, keyed `InstanceBatcher` groups, and the `Library::load`
name check. Still missing from that batch: an `InstanceBatcher` drain
that hands groups over without drawing, and a breaking-change callout
for serial E2E dispatch (commands now time out in managers that never
registered them).

New asks, biggest first:

- 3D world: a `character3d` controller (ground query, slopes, step-up,
  mantle, ladders), a `collision3d` world (AABB/OBB/cylinder/mesh/
  heightfield shapes, broadphase, raycast/overlap/push-out, material
  id on hits), a shared `Heightfield` sampler with tiled mesh building,
  chunked `InstanceField` LOD with scatter, `ProximityPool` for
  player-centred entity pools, and steering helpers over terrain.
- Rendering: `SceneLights` broadcasting sun/ambient/fog/point lights
  to every registered shader with a GLSL `#include` for the shared
  chunks, a directional `ShadowMap` pass plus blob shadows, a
  `time_of_day` plugin feeding it, `RenderView` (camera, target,
  frustum, LOD scale) with a world post-process chain, water surfaces
  with floating objects, and `house_of_cards` atlas mode (one instanced
  call for unique far models), an eye-position instead of a whole
  camera, and a caller-owned instance buffer.
- Positional audio: a camera listener with `play_at(name, position)`,
  per-sound falloff/range/voice cap, sound aliases for overlap, and
  looping ambient sources tied to entities. See also Voice_ah below.
- Loading/levels: a model library that shares textures by hash, reads
  glTF header bounds and loads deferred under a frame budget; a
  `level` plugin (typed entity registry, folder loader, write-back);
  level-scoped entities/caches with unload and test-reset hooks.
- Editor: an `editor3d` plugin (picking, gizmos, dirty set, undo via
  `CommandHistory`, save hook, E2E commands) and a standalone
  `bug_note(dir)` playtest helper (text, screenshot, build id, context).
- App/ECS ergonomics: `app_states` (one gated manager instead of one
  manager per state), a small `State<E>` with enter/exit hooks, a
  `Reveal` open/close helper, `run_if(in_state(...))` gating, generic
  `expect_state`/`set_state` E2E commands, enums saved by name,
  `get_unique<A, B>()`, one-call singleton add/register, named system
  groups, a settings field table generating JSON plus generic
  `set_setting`/`expect_setting`, `register_expect_flag`, and an
  input focus stack so overlays stop hand-rolling input gates.
- Performance defaults (valley pass, 8.7k entities): per-component
  membership lists so systems/queries stop scanning every entity, a
  component generation counter, cached singleton handles, a spatial
  index with a static/dynamic split, persistent instance buffers as
  the only easy instanced path, interned asset handles instead of
  per-frame string hashing, a shader uniform cache, and the E2E runner
  keeping its own pending-command list.
- Profiling: nested zones, an overlay with flamegraph export, GPU
  timers, render counters (draws, buffer creates, binds), entities
  visited per system, machine-readable `dump_profile --json` with a
  diff tool, spike capture, allocation counts, instructions-retired
  per frame, per-call vs per-frame zone averages, and windowed stats
  via `reset_profile`.
- E2E: `expect_screenshot` baselines with a tolerant diff honouring
  `--update-baselines`, script headers (`# spawn:`/`# timeout:`/
  `# flags:`/`# requires:`/`# batch:`) with a shipped parallel runner,
  per-process temp settings/saves in test mode, 3D player/camera/
  raycast commands (with the controller/collision plugins),
  `expect_screen_luma`, window-size commands, and blocking multi-frame
  commands the runner waits on.
- Smaller items: audio buses with ambience routing, settings presets
  that flip to Custom, live-reloadable `tunable<T>` values, capturing
  any view to an image off the main thread, fonts loaded at the
  display's pixel size, interior lighting zones, skeletal animation,
  closed captions driven by `sound_system`, window min-size/centre/
  fit helpers with deferred resize, and the `files.cpp` Windows guard
  superseded by `config.h` (define the none backend instead of
  undefining raylib).

### Pharmasea — onboarding audit (`pharmasea/AFTERHOURS_GAPS.md`)

Most of this file is `[ADAPTER]`/`[VERIFY]` work in Pharmasea itself
(threading, seed, handshake, codec, save proof) and is deliberately
not filed here. The library asks:

- Watch list, already tracked in the afterhours-online backlog below:
  the ECS/session adapter decision (G-P1), snapshot buffer/pacing
  helpers (G-P2), the DNS/IPv6 endpoint contract (G-P3), a pre-accept
  admission hook (G-P4), CI-built GNS distribution artifacts (G-P5)
  and the Steam bootstrap split (G-P6).
- G-P7: a reusable intro/loading plugin (scene-sequence runner, themed
  logo/engine cards, a loading scene fed by external progress).
- G-P8: instancing helpers around `InstanceBatcher` — per-instance
  tint, a `DrawModelEx`-equivalent transform guarantee, batcher-owned
  default shader, a render-pass flush hook, and an explicit guarantee
  that instanced cleanup leaves the VAO safe to mix with plain draws.
- G-P9: reference wiring for E2E `--time-scale` (substep, don't scale
  dt), so each consumer stops rediscovering the two failure modes.
- G-P10: a usable default font in headless raylib mode, plus a
  headless-safe font-load helper; text drawn before fonts load
  currently segfaults inside raylib. Same family as Kart's headless
  font item above.
- G-P11: a countdown form of `timer::HasTimer` with a serialization
  hook (or document it as ephemeral-only).
- G-P12: make `RngStream` bit-stable across STLs (specified seed hash
  and draws instead of `std::hash`/`std::uniform_*_distribution`);
  the `RandomEngine` name also collides with consumers' own.
- G-P13: a `pathfinding` serialization hook, a pluggable grid
  neighbour/cost provider, and a parity example.
- G-P14: an allocator/arena-backed way to materialize query results
  (or document the scratch-vector pattern as the intended one).
- G-P15: a data-bound layer over the imm suite — form rows from value
  pointers (`form.slider("Volume", data.master_volume)`), data-bound
  lists, a menu/settings shell, and a bridge for rect-based UIs to
  migrate screen-by-screen (~3,912 hand-rolled lines in this game).
- G-P16: a settings + key-remapping service: a versioned store
  (`.version(n).migrate(old, fn)`) so adding a field stops breaking
  saves, plus a press-any-key remap widget with conflict UI.
- G-P17: prefab/component-bundle authoring — named bundles with
  spawn-with-overrides (`prefabs::define("ice_machine", ...)`),
  composing with per-component serialize order (~1,719 lines of
  `make_*` functions here).
- G-P18: a save-game versioning/migration envelope (current version,
  ordered migration chain, header-only preview, Ok/Migrated/Corrupt/
  TooNew), since saves and network snapshots share the blob.
- G-P19: one attachment relation (sockets, type filters, pose
  inheritance, single-parent invariant, detach on cleanup) instead
  of per-pair held-item/furniture/rope bookkeeping (~450 lines).
- G-P20: a `TriggerVolume` family (entrant counting, phases,
  validation hook, progress rendering) with multiplayer entrant
  semantics solved once; distinct from G-P11's countdown timer.
- G-P21: an NPC queue utility (join/advance/at-front callback);
  state machines stay game-side, the line skeleton does not (~300
  lines per game with a queue).
- G-P22: a `WorldLabel` component (text, icon, billboarding,
  distance fade) for nameplates, order bubbles and debug labels.
- G-P23: a tile-grid procgen toolkit (`wfc`, ASCII `stamp`,
  reachability `validate`) with engine-guaranteed determinism.
- G-P24: a live ECS debug inspector (world picking, component
  browse/edit, watch list) on the existing layout-inspector and
  profiling pieces.
- Deliberately not filed by Pharmasea: drink recipes, customer
  decision policy, FSM conversions, economy, map content, network
  packets/authority, tutorial content, minigame scoring, intro art.

### Pumpkin Beachball — rendering review and audits (`pumpkin-beachball/AFTERHOURS_GAPS.md`)

The ranked screenshot findings are game-side and mostly fixed in the
game; the library items (letters are the source file's):

- A: a failed screenshot capture should fail E2E (or be spelled
  optional); the NONE stage currently passes with no screenshots.
- B: `measure_text` returns {0,0} in the NONE backend while the
  same-named platform method estimates; give the free function the
  deterministic estimate so headless layout tests mean something.
- C: normalize `draw_triangle` winding so NONE and raylib agree.
- D: a `texture_is_usable()` capability query and a metadata-only
  image-size query (games currently duplicate PNG aspect tables for
  headless clamps).
- E: a first-class deterministic-render signal (`testing::is_e2e()`)
  plus `wait_seconds` (sim time headless, wall time windowed); FPS
  and frame counts are currently neither.
- F/T: expose the presented frame (size, letterbox, screen-to-logical
  point map) and a `present_logical` helper; offer presented-frame
  capture alongside canvas capture.
- G/L: a raw-draw text-field helper (state + update over the char
  queue, clipboard paste) for games that don't adopt the UI system.
- H: a cross-backend local date/time helper.
- I: always-available trailing-window frame-rate statistics.
- J: `draw_text_fitted` / ellipsize helpers for the raw text API.
- K: a header-only list-menu navigation helper for raw-draw games.
- M: a shipped multi-process E2E runner (spawn, free ports,
  `wait_for_log`, unified failure tails). Same ask as Pharmasea G-M4.
- N: `RunConfig.fixed_dt` with an accumulator and max-steps clamp.
- O: gamepad stick-edge helpers and E2E gamepad injection. Same ask
  as Mailboy/Cartographer above.
- P: a header-only string-to-string settings file with no JSON
  dependency for small games.
- Q: afterhours-online `SnapshotBuffer<T>` and a wall-clock
  `RateGate`; see the online backlog below (OG-05).
- R/S: Windows/strict-compiler portability — guard `<cxxabi.h>` with
  `__has_include`, and spell concept placeholders with `std::declval`
  instead of compound literals. Both fixed in Pumpkin's vendored
  tree; still need upstreaming.
- U: typed-arg accessors and a `require_state()` helper for E2E
  command definitions (one game's command file is 719 lines).
- V–Z: juice/steering/collision helpers — horizontal-velocity
  approach, projectile-intercept and braking-arrival, a `ReadyLobby`
  ready-up helper, squash/shadow/offscreen-marker helpers, and swept
  ellipse collision math in a `physics2d` header.

### Voice_ah — 2026-10-24 (`voice_ah/AFTERHOURS_GAPS.md`)

Predates the last collection but was missed; collected now.

- Popups need a reserved overlay band: `render_layer` is one global
  sort key, a dropdown tray only gets `+1`, and a later `text_area`
  (box +1, lines +2, cursor +10) paints over the open list. Suggested:
  tray at `render_layer + OVERLAY_BASE` (the drag overlay already
  uses 1000) or a second popup pass. Workaround in game: layer 20.
- Procedural audio (every sound is synthesized at runtime):
  `load_sound_from_samples(span, rate, channels)` instead of raw
  `raylib::Wave` fields (Mailboy hand-rolled the same thing);
  `StopSound`/`SetSoundPitch`/`SetSoundPan`/`PauseSound` wrappers;
  `SoundLibrary::add(name, SoundType)` for generated sounds; a raw
  `AudioStream` callback wrapper; a playback-position query;
  `graphics::Config::audio` or an RAII device guard so `ui::run`
  covers audio; backend-independent `export_wav`; a one-time warning
  (longer term sokol_audio) when the stub backends silently drop
  sound; and a record device so tests can assert what played.

### afterhours-online backlog (by reference)

The plugin's own trackers stay the source of truth and are not copied:
`pumpkin-beachball/docs/afterhours-online-gaps.md` (OG-01…OG-23) and
`afterhours-online/docs/gaps.md` (items 1–12). Status per Pharmasea's
audit: OG-01…OG-03 (terminal disconnect events, capacity rejection,
disconnect reasons/stats) landed upstream 2026-11-05. Still open and
asked for by more than one game: the ECS/session layer decision,
snapshot interpolation and send pacing (Pumpkin Q, Pharmasea G-P2),
the typed-packet codec, handshake-server, per-peer RTT, endpoint
parser and connect-attempt helpers (Pumpkin ON-1…ON-6, now
OG-18…OG-23), DNS naming, distribution artifacts, and the Steam seam.
Pumpkin's `notes/afterhours-online-gaps.md` is an older subset
(OG-01…OG-15) of the same tracker; the `docs/` copy wins.

### Puzzle — `armchair_coach/puzzle/design/docs/afterhours_gaps.md` (missed nested path)

Open as of 2026-09-07; items 1–4 and 13 already fixed upstream and
omitted, and the source notes 14, 16, 17 and 21 landed upstream after
its last pass. The UP-07/UP-08 references above are this project.

- 5/6: no player-findable file path (`files::get_documents_path()`,
  plus `files::reveal(path)`), blocked by `platform_folders.h`
  carrying non-inline definitions that allow only one include site.
- 7/8 (urgent, own file `afterhours_urgent_perf_regression.md`):
  `capture::record` builds a `std::string` per draw while disabled,
  and `warn_on_missing_glyphs` re-decodes every string per draw —
  together ~1.7–2.1x on the node/wire renderers.
- 9: no `SystemManager` profiling hook, so library systems are
  invisible to `dump_profile`; Puzzle offers its 517-line profiler
  upstream. Same instrumentation point Cartographer's profiling asks
  and the crash handler below want.
- 10: no rectangle algebra (pad/cut/align over `RectangleType`); a
  224-line header with 613 uses in this consumer alone.
- 11: the letterbox transform is private to `input_system`, duplicated
  per consumer, absent on sokol, and has no inverse; expose
  `content_viewport()` plus both point maps to both backends. Extends
  the withdrawn Pong letterbox note: presenting is covered, mapping
  points both ways is not.
- 12: no blend-mode API or transition counting; per-blit blend pairs
  cost 3.8 ms/frame of batch flushes for 0.005 ms of blits.
- 14: the UI plugin costs 37% of a frame with no visible UI —
  singleton-only systems still iterate every entity, `std::bitset`
  access is four calls at `-Og`, `has_child_of` scans 128 slots, and
  retired entities iterate until cleanup. Same root as Cartographer's
  valley performance asks.
- 15: `logging.h` cannot write to a file; a shipped build's log is
  unrecoverable, and pre-init lines need a capped buffer. ~30-line
  sink offered upstream.
- 16: `VALIDATE` ships as a no-op function that still evaluates its
  arguments in release; ship the macro form instead.
- 17: nothing catches a crash, including the library's own deliberate
  `abort()`s; wants an opt-in `crash::install(report_path)` writing
  signal, backtrace, current system and log tail.
- 18: wrapper holes push consumers back to raw raylib — the whole
  CPU-side Image family (43 sites here), `StopSound`/`IsSoundPlaying`
  (see Voice_ah), borderless/window-state queries, a test-aware
  `get_key_pressed()`, `distance_sq` hidden by the `Vector2Type`
  guard, `action_pressed` conveniences, and no public setter behind
  e2e's right-button hold.
- 19: `build_font_atlas` hardcodes the row packer and 1px padding
  that overflow large atlases (the library's own 556-codepoint
  default is the worst case), and a hardcoded bilinear filter;
  wants padding/pack-method/filter as defaulted parameters.
- 20: `setting_row` unconditionally overwrites the caller's font
  size and label font, and applies a margin after the overrides
  merge, so restyling cannot reach the text.
- 21: the imm render pass clears `capture`, so only UI draws survive
  for `expect_drawn`; clear on a frame boundary (or add `mark()`)
  so world/document draws are assertable too.
- 22: `terminal::Console` history cannot be reset (`clear()` clears
  output only), so history leaks across e2e scripts and documents;
  wants `clear_history()` and a public record-without-execute step.
- Design constraint on all of the above, worth adopting as library
  policy: opt-in and free when off — at most one predictable branch,
  ideally compiled out, because consumers develop at `-Og`.

Companion file `afterhours-focus-gaps.md` (2026-08-10): the D33–D36
focus-ring/hover/tabbing fixes were patched into Puzzle's vendored
tree and should be checked on the next bump rather than re-filed.
Still needing a maintainer decision: hover cannot reach tray
children (split `can_be_focused` structurally, not via the public
skip flag), no scroll-into-view for keyboard focus, and no focus
groups (arrows scoped to a group, Tab between groups).

### Wordproc — `wordproc/docs/afterhours-gaps.md` (2026-09-14, against c5cfd35)

- Platform: Emscripten stack reporting in `crash_handler`, backend
  registration/capture selected by platform instead of shared Metal
  hooks, `RunConfig::display` honoured by sokol's `run()`, a truly
  asynchronous native-dialog completion path, and atomic writes with
  unique temp files, fsync, and a streaming writer.
- Input/UI: injected right-button pressed edges in e2e (see Puzzle
  18), exact-modifier chord matching with a specificity rule,
  horizontal dropdown placement (X currently translated by zero),
  menu-row theme/hover/padding inheritance, and checked/radio menu
  items with bounded scrolling for long menus.
- Tests: sokol draw-capture hooks so `expect_drawn` works on Metal,
  and harness argument compatibility (`--test-script=path`,
  `--e2e-timeout` spellings).

## Collected from sibling projects, 2026-10-26

One-line each; full writeups stay in the source file. Items are as-reported from
each project's gap file (triage date/pin noted per project) and not all
re-verified against current source; the header caveat applies. Items verified
already fixed upstream are omitted, not re-filed: dance `--headless` wiring and
`fixed_dt`/`sim_steps`; kart `--screenshot-dir`, `--e2e-speed`, `opacity_pct`
alpha scaling, dim-aware `resolve_gap`, `apply_overrides` forwarding;
cartographer shared command pack (rejected, see above), settings path override
(`set_path_override` exists), `mk_next`; mailboy `set_path_override` claim
(false — the API exists); floatinghotel `text_area` placeholder, font-coverage
helpers (both backends record cmap now), per-side borders (9eb0796), font tiers
(UP-22); hanabi #457 quoted args and #59 space values (UP-19), #256/#562
Super injection (UP-18). Puffin (`hanabi/puffin_gaps.md`) is a Hanabi-vs-Puffin
product-feature comparison, not library gaps, so it is excluded. Pong (below)
was collected after the breadth ranking; its items are not folded into the
ranked counts.

### Ranked by breadth — which help the most projects

Counted over the 7 sibling source projects. A project counts if it has ≥1
collected ask in the theme. Themes are workstreams, not single fixes; the
per-project sections below stay the detail.

**4 projects**
- E2E assertions — Hanabi, Cartographer, Floatinghotel, Dance. Colour /
  absent / scroll-offset / clipboard assertions (#61/#308/#483, #104, #408,
  #456); `assert_ui` matching any element with a label (#73);
  `expect_focus` / `expect_hovered`; click-by-label that fails when covered;
  quoted property values; styled-span joining; clipped-row matching;
  hidden-widget assertions; retrying asserts; sokol capture recording so
  `expect_drawn` works there.
- GPU + font resource lifetime — Hanabi, Floatinghotel, Kart, Cartographer.
  Destroy-free timing, max texture dimension, GPU bytes held, font catalog /
  collection faces / unload cap / cache generation; atlas never emptied;
  staging-texture leak; retained texture components surviving a texture-free
  widget; invalid headless default font; glyph-packing failure reporting.
- Layout sizing / overflow — Hanabi, Floatinghotel, Kart, Cartographer.
  Flex-grow, unpadded-element screen fraction, baseline alignment, rows /
  controls shrinking below labels, expanding controls warning early,
  checkbox overflow, `with_padding` doing nothing on a label-only button.
- Focus ring — Hanabi, Floatinghotel, Cartographer, Kart. No
  `:focus-visible`, three outlines instead of one, one app-wide offset, ring
  drawn regardless of movement; keyboard-only rings not exposed;
  per-component opt-out and styling; `disable_rounded_corners` yielding a
  rounded ring.

**3 projects**
- Background jobs + frame-safe delivery — MyNameChef (AH-09), Floatinghotel
  (U1), Hanabi (#580, #587, #546). Owned workers, cancellation, ECS-thread
  delivery, generation-checked refs, frame-wake contract.
- E2E runner reliability — Hanabi (#39, #40, #223, #591), Cartographer
  (unknown-handler across managers, unread injected press), Floatinghotel
  (host-refresh wait times out without failing).
- E2E input injection — Hanabi (#285, #50, #54, #172, #230, #232, #407, #60,
  #526, #405), Mailboy (gamepad), Cartographer (`mouse_down` press edge).
- Logging + host contracts — Dance (crash recursion, `log_file`,
  `log_once_per`, provider replacement), Mailboy (statement-safe macros,
  host-macro list), Cartographer (include-order docs).
- Rendering primitives — Hanabi (#13, #15, #78, #80, #81, #92, #102, #107,
  #110, #111, #327, #86, #101, #375), Floatinghotel (styled-label ellipsis
  / weighted runs / wrapped inset, nominal font pixels, tree chevrons),
  Cartographer (gradient fill + line primitive at imm level).
- Text + text input — Hanabi (#51, #62, #105, #56, #57, #65, #67, #257,
  #258, #259, #264, #305, #306, #590), Floatinghotel (text-area quirks,
  rich text in a single label, U9 normalization), Cartographer (label
  word-wrap).

**2 projects**
- Scroll anchors / restoration — Hanabi (#30a, #476), Floatinghotel (U7).
- Read-only selection — Hanabi (#37), Floatinghotel (U8).
- Cache / memory budgets + attribution — Floatinghotel (U3), Hanabi (#585,
  #586, #589).
- Focus-scoped shortcuts — Floatinghotel (U5), Cartographer (shortcut
  ownership, unconsumed actions, raw handlers).
- Text measurement / introspection — Hanabi (#74, #116, #135, #146, #224,
  #286), Floatinghotel (label-fit probes, layout snapshots, reading
  positions, font metadata).
- Frame / host contract — Hanabi (#541–#545, #547–#549, #374, #595, #597),
  Floatinghotel (sokol pacing, startup wait, native/dock resize).
- Slider — Cartographer (track/fill/knob), Kart (label overflow, colors).
- Absolute positioning — Hanabi (#93, #97, #222), Cartographer (absolute
  child of a button + translate).
- Layers / transforms / clipping — Hanabi (#63, #64), Cartographer
  (`with_rotation`, clip-path, layers, nested render textures).
- Validation / diagnostics — Hanabi (#53), Cartographer (`mk()` conflict
  diagnostics, validation-log throttle).
- Platform integration — Hanabi (#16, #36, #32a, #33a), Floatinghotel
  (macOS menu, tab keyboard injection, dock verification).

Everything else helps one project; see the per-project sections below.

### MyNameChef — AH-01..AH-14 (101-issue review, 2026-09-23, against 12a4571)

- AH-01: RAII collection binding plus collection-bound system execution, so
  worlds, nested scopes and exception restore stay aligned without raw pointers.
- AH-02: session reset contract — generation token plus reset/dispose callbacks
  for systems and caches, so loaders/latches do not outlive their operation.
- AH-03: simulation driver with init/ready/running/finished/failed states, fixed
  step, speed multiplier, pauseable group, resettable accumulator, `run_until`.
- AH-04: ordered event phases and deferred mutation helpers; cascaded events
  drain before completion with a work limit that errors instead of looping.
- AH-05: canonical snapshots with caller-supplied stable identities, ordering,
  deterministic encoding/hash and field-level diff helpers.
- AH-06: versioned, reusable state codecs with a shared envelope, migrations,
  typed decode errors and checksum verification before use.
- AH-07: staged world restoration — validate in a candidate world, discardable
  on failure, commit only when the whole payload is accepted.
- AH-08: world-owned, serializable deterministic RNG service with named streams
  and full consumed-state save/restore.
- AH-09: general async task service — owned workers, cancellation, ECS-thread
  delivery, generation-checked entity refs. See also U1, hanabi #580/#587.
- AH-10: result-returning `write_atomic` (unique temp sibling, checked
  write/flush/close/replace) plus confined path resolution; use in settings.
- AH-11: injectable file roots before any test initialization, plus a scoped
  temp-dir test fixture with deterministic cleanup.
- AH-12: unified headless runtime contract — logic-only backend, synthetic input,
  supplied resolution, CPU text measurement, no window/audio/GL init.
- AH-13: machine-readable test result/discovery contract (JSON/JUnit, test IDs,
  skips with reasons, empty-discovery policy, exit-code semantics).
- AH-14: documented, tested minimal consumer builds and headless integration
  examples (pure ECS, graphical UI, logic-only tests, offscreen).

### Endless Dance Chaos — bump a2f125d → d1d7f0e; bot playtests

- `builtin_profile::enable()` installs a provider that can only return empty
  when profiling is compiled out; `dump_profile` now fails loudly instead of
  printing `Top 0`, but `enable()` still does not warn at install time.
- `crash::report()` logs through `log_error`; a host whose `log_error` asserts
  recurses signal handler → assert → abort → handler. Use a non-re-entering
  path or document a non-aborting `log_error` requirement.
- `log_file.h` hooks `log_sink_fn`, but only afterhours' own logging calls the
  sink; under `AFTER_HOURS_REPLACE_LOGGING` host logs bypass it entirely.
- `log_once_per` is defined only when logging is not replaced, yet
  `window_manager.h` calls it; document the required host shim shape.
- `builtin_profile::enable()` silently replaces a custom provider; warn or
  preserve instead of discarding it.
- The SOKOL_IMPL TU must include two afterhours headers (`image_decode.h`,
  `capture_impl.h`); the requirement lives only in header comments.
- Custom `assert_*` E2E commands fail on first evaluation; only `expect_text`
  retries. Offer a retrying-assert helper so apps stop re-deriving `eventually_`.
- Not filed (verified closed): `--headless` `RunConfig` wiring,
  `fixed_dt`/`sim_steps`, `wait` batch-boundary resolution (already above).

### Mailboy

- Gamepad injection is missing: e2e `test_input` injects keys/mouse/wheel/pinch
  only; gamepad buttons/axes bypass the injector. Add queued gamepad
  press/axis state.
- `translation.h` includes fmt before any `<cstdlib>`; fmt 11.2's `format.h`
  uses unqualified `::malloc`/`::free`, so a TU reaching fmt without a prior
  `<cstdlib>`/`<iostream>` fails on newer clang. Include `<cstdlib>` first.
- Document the full required host-macro list (`RectangleType`, `Vector2Type`,
  `TextureType`, `ColorType`, `FontType`, `Vector3Type`) in one place, or
  provide raylib defaults; the failure today is a cryptic type error. Also
  cartographer's include-order docs ask.
- Document that replacement logging macros must be statement-safe
  (`do/while(0)`); `crash_handler.h` uses `log_error` in brace-less `if/else`.
- Not filed: zig/LLVM 21 miscompile (toolchain, root-caused, app-fixed),
  `set_path_override` claim (false), fmt/json vendor bumps (not afterhours).

### Cartographer

- E2E: built-in menu-flow commands (`click_btn`, `expect_label`,
  `expect_app_state`, `set_volume`, `check_volume`) and built-in commands for
  the `terminal::Console` plugin.
- E2E: `register_unknown_handler` fails commands its own manager does not
  consume on the first frame, so with several managers it rejects commands
  meant for another one. Distinct from the rejected automatic-registry ask.
- E2E: built-in click-by-label that hit-tests at the element's centre and fails
  when another element is on top or the element is not rendered.
- E2E: `expect_focus` / `expect_no_focus`, `expect_hovered`.
- E2E: `mouse_down` sets `press_frames = 0`, so the press edge exists only
  for systems after the handler; use the one-frame survival window that
  `simulate_mouse_press` already uses.
- E2E: report an injected press that no system read; today the step passes
  silently whether the click did anything or not.
- E2E: a screenshot stalls its frame ~0.6s at 2560×1440 and the stall lands in
  the next frame's dt; capture needs a fixed-dt mode.
- UI: structured `mk()` ID-conflict diagnostics with a suggested fix and
  nearby hierarchy context.
- UI: a switch to disable or throttle noisy per-frame validation logs.
- UI: a built-in contrast checker returning a ratio for a text/background pair.
- UI: configurable minimum target sizes plus optional auto-padding enforcement.
- Components: value pill, tab control (active indicator, paper-tab variant),
  compact settings list (dividers, label/value alignment), divider,
  `with_720p_size(w, h)` convenience, typed theme-palette accessor.
- Tooltip: keyboard-focus support (only `hot_id` is walked); per-tooltip corner
  radius/visual overrides (`RenderTooltip` reads the whole context theme);
  a placement setter (`component_init.h` hardcodes Below); refresh/remove
  tooltip config on immediate rebuilds (`addComponentIfMissing` ignores
  changes and leaves cleared tooltips attached).
- Layout: single-side `Margin`/`Padding` constructors (`Margin::left(...)`,
  `Padding::horizontal(...)`).
- Transforms: `with_rotation(deg)` on `ComponentConfig` plus rotated layout,
  hit testing and focus rings; a keyframe/timeline helper (offset keyframes,
  per-segment easing, reversible playback); an "inert while fading" flag
  (opacity-0 elements still take clicks/focus); clip-path / non-rectangular
  clip; an offscreen layer helper with premultiplied-alpha-correct
  compositing; nested render textures.
- Drawing APIs: `Effect` vec3/matrix/vertex-shader support; a matrix compose
  helper; a pixel/image sampling helper; per-draw filter on imm sprites; a
  shared presentation path for menu/pause/loading screens; frame recording
  with fixed-dt playback; an incremental loader with a per-frame budget;
  `Library::load` should check `contains` before parsing (double-load leak);
  gradient fill and a line primitive at imm component level.
- Focus: per-component focus-ring opt-out (only theme-wide thickness 0
  today); focus-ring styling (offset, rounded corners, spread halo, hover
  offset, transition); a debug-name `is_hot` / `is_focus_visible` query
  readable from render systems; choosing the initial focus ("no initial
  focus" / "focus this first"); an automatic `Grab` should keep the previous
  `focus_modality` instead of lighting a ring without user input.
- Settings journal: an absolute child of a button does not land at
  `with_translate` relative to the button box; `with_padding` on a label-only
  button does nothing (warning does not mention buttons);
  labels cannot word-wrap (only text areas have `with_word_wrap`); chamfered
  corners; `with_icon` is fixed at 60% of button height with no override, is
  always a start-aligned flex child, and works only on `button`;
  `FontManager::load_font` should report glyph-packing failures instead of
  leaving only a raylib warning.
- Settings plugin: JSON comment-preserving writes or an official JSON5
  output mode. Path override is covered by `set_path_override`, not filed.
- Input: distinct axis held values vs activation edges (a held trigger stays
  in `inputs_pressed`); virtual-controller availability plus persistent axis
  injection in E2E.
- Slider: track/fill/knob styling — the handle takes the track background,
  with no fill segment or knob size.

### Kart — re-triaged 2026-08-29 against fc4d625

- `GetFontDefault()` returns an invalid font in headless mode; `font_helper.h`
  and `utilities.h` load it into `DEFAULT_FONT`/`SYMBOL_FONT` with no
  headless branch.
- Checkbox internal layout overflow: `checkbox_row` children are often taller
  than the row, producing `checkbox label extends outside parent`.
- `imm::slider` with a label overflows its parent unconditionally (label at
  0.5 + background at ~1.0 of the parent width); the track/handle colors are
  also not overridable per call site.
- `disable_rounded_corners()` yields a rounded focus ring: the all-zero bitset
  means `HasRoundedCorners` never attaches, so `focus_ring_for` falls back to
  the theme radius. Attach whenever the corners value is present.
- Warn when a new built-in E2E handler starts consuming a command the consumer
  already handles (kart's duplicate `disable_animations` was silently
  shadowed); or let `register_builtin_handlers` take an opt-out set.

### Hanabi — triaged at 1ac6db2; full table in `hanabi/afterhours_gaps_index.md`

- Focus ring: no `:focus-visible` (library rule is "after any interaction");
  the ring is three outlines, not one; its offset is one app-wide number; it
  is drawn regardless of whether focus moved. #83/#265/#266/#267, #72 fixed.
- Every click on a `HasClickListener` moves keyboard focus to it; there is no
  activate-without-focus. #592.
- Text: read-only text is not selectable (#37, see also U8); no way to ask
  where a piece of text landed (#51, still open); styled spans lose a
  monospace block's columns (#62); the placeholder colour is a frame-wide
  global (#105); no way to ask how much of a string fits in a width (#116);
  `wrap_text` costs O(words) measures and O(words) strings (#135).
- Text input: a new `text_input` cannot be focused programmatically (#56);
  `text_input` blurs itself on Escape (#57); padding derives from field
  height (#65); multi-line is a different widget, not a mode (#67); no
  delete-to-line-start action (#257); `expect_input_text` cannot see a
  multiline field (#258); the script parser has no `\n` escape (#259);
  `default_keymap()` is not macOS-correct (#264); `text_area` re-wraps every
  frame bypassing `TextMeasureCache` (#305); `with_auto_grow` will not return
  its row count (#306).
- Layout: no flex-grow to pin a trailing element right (#18); grid snapping
  quantizes child positions (#71); an unpadded element silently gets a
  fraction of the screen (#76); a row cannot baseline-align its children
  (#88); an absolute child can only be placed from the leading edge (#93),
  cannot be `percent()`-sized (#97), and is still counted in its parent's
  flow (#222); `Dim::Percent` ignores the child's own margin (#276).
- Layout introspection: the resolved layout tree cannot be walked (#74);
  nothing reports the size of the tree just built (#146); a scroll view is
  addressable only by debug name (#147); a widget cannot know its own
  position on the frame built (#286, still open); nothing says how tall a
  child would be (#224).
- Identity: identity is the slot, so state re-points at another row (#171);
  an entity created this frame is not findable by id (#70); an imm subtree
  built twice from one call site collides unless the caller salts `otherID`
  (#596); closed popovers still resolve and retain a UI entity (#525);
  a popover dismisses before its body runs when focus leaves the panel, so a
  row press is lost (#599); no deactivate hook for conditional systems (#581);
  two view trees in one window is not a notion the library has (#335); tab
  order cannot be scoped, so Tab walks out of a split pane (#336).
- Rendering: `draw_texture_pro` has no alpha blending (#13); low-alpha
  `with_custom_background` renders opaque (#15); a container cannot draw over
  its own children (#63); no window-level chrome / render layers (#64);
  `draw_circle_v` truncates its centre to whole pixels (#78); every box
  rasterizes 1px bigger and 1px up-left (#80); per-corner rounding bits are
  named for the opposite corner (#81); primitives are not antialiased, MSAA
  is hardcoded off (#92); `on_draw_fg` gets a scaled rect and no scale
  (#102); a selected row's fill is the row's own background box (#107); a
  hover highlight is the hit rectangle (#111); nothing rounds a widget's
  origin (#110); no draw-only element — a decorative mark costs an entity
  (#327); a capture emits pixels and no geometry (#86); no supersampled
  capture (#101).
- GPU/fonts: destroying a GPU object does not free it until next frame (#212);
  `load_texture` has no max dimension (#125); nothing says how many GPU bytes
  are held (#126); no installed-font catalog (#571); path-only font loading
  cannot select collection faces (#572); loaded font IDs cannot be unloaded
  and cap at sixteen (#577); font replacement has no cache generation (#579).
- E2E runner: a single-script run never fails (#39); the last command's
  result is never observed (#40); no worked example of an e2e host loop (#41);
  no wall-clock wait — a worker holding real seconds cannot be awaited (#591,
  extends #223); the script deadline is seconds fed by the host's `dt` (#223).
- E2E assertions: a script can assert a rect and a string, never a colour
  (#61/#308/#483); a script cannot assert an element is absent (#104);
  `assert_ui` matches any element with that label (#73); `assert_ui` cannot
  see a scroll offset, though `dump_ui_node` prints one (#408); no clipboard
  assertion despite exposed clipboard reads (#456).
- E2E input: every element-addressed input command is a click (#285);
  `check_single_action_impl` ignores the injected reader (#54); graphics-layer
  key reads bypass the injector (#50); input injection needs the e2e plugin
  compiled in (#172); `mouse.pos` is NaN until the first mouse event (#230);
  a coordinate test cannot state its own precondition (#232); an injected
  wheel event is delivered on two frames, so a script cannot spell one notch
  (#407); sokol's drag-and-drop cannot be turned on (#60); synthetic
  right-click misses direct button polling (#526); trackpad and wheel arrive
  as the same float, so one `scroll_speed` cannot serve both (#405).
- E2E resize: no way to drive a live window resize from the library or its
  runner (#594); the macOS backend paints a live-resize step on the next
  display-link tick, so applied sizes go unpainted (#595); the Metal pointer
  is letterboxed against an app-owned resolution the library never refreshes,
  while the draw path is not letterboxed (#597).
- Frame/host contract: Metal ignores `RunConfig::target_fps` (#541, see also
  floatinghotel sokol pacing); no event-triggered request-frame primitive
  (#542); clear, emit, layout, input and draw are indivisible (#543); no
  public non-consuming input-activity snapshot (#544); window exposure and
  backing changes are hidden from the host (#545); futures and SSE have no
  frame-wake contract (#546); timers cannot publish their next visual deadline
  (#547); `dt` is callback time, not admitted-frame time (#548); no headless
  cadence harness for the production host loop (#549).
- Background work/memory: no cancellable background-job primitive (#580, see
  U1/AH-09); no frame-safe mailbox for background completions (#587, see
  AH-09); no memory-pressure/cache-purge event (#586); no retained-byte
  attribution by system/component (#585, see U3); no per-system CPU
  accounting seam (#589).
- Crashes/visual: `set_window_size` tears down the render target mid-pass and
  aborts the process (#374); a focused `text_input`'s border loses its top
  edge to the field's own clip (#375); no atomic scroll-to-end operation
  (#476); a wrong layout is corrected silently, then warned about forever
  (#53); button variants drop per-widget text inset (#590).
- Platform/misc: no OS appearance (light/dark) query (#16); no app cache dir
  distinct from the config dir (#36); a container cannot report hover unless
  clickable (#38); widget callbacks outlive their frame, with no imm
  `on_submit` (#45); `ctx.theme` is one global read at render time (#90);
  no scroll-anchor / preserve-position-on-prepend (#30a, see U7); scroll is a
  raw wheel-delta add with no smoothing (#30b); `get_resource_path` resolves
  from CWD, not the exe (#32a); no menu bar, notifications, hotkey or
  Spotlight (#33a, see floatinghotel macOS menu); text editing has no
  imperative native-responder command surface (#565); modifier release state
  has no Super slot (#568; UP-18 covered injection, release-slot state
  unconfirmed).
- Animation: no property tween / animation helper (#2); no per-item stagger /
  delay (#AN-8); no exit/leaving animation (#AN-9); no one-shot
  state-change trigger (#AN-10); no shimmer / gradient-mask primitive
  (#AN-11); no colour input of any kind (#58).
- Perf: `ComponentConfig` is copied three times on the way in (#181); the
  focusable set is a `std::set` rebuilt every frame (#183); a component is
  two cache misses to write four bytes (#160); the first draws cost 5-8x
  with no pre-warm (#155); a scroll view clamps against children that are
  not there (#163).

### Floatinghotel — `floatinghotel/docs/afterhours-gaps.md`

- Draw capture on sokol: only circle and triangle call `capture::record`
  (2 sites vs raylib 11, none 12), so `expect_drawn` / `dump_draws` are
  still mostly no-ops on sokol.
- `text_area` lines overflow their own field (`text_area_line` wider than
  the field, height 0) — still the containment-check noise.
- Sokol atlas fills and is never emptied: UP-17 added expansion (cap 4096)
  and fallback drawing; the atlas still never shrinks or empties.
- `capture_impl.h` leaks one staging texture per screenshot in non-ARC
  builds; release `staged` after `getBytes:`, or document the ARC
  requirement. Headless sokol also has no autorelease pool per frame.
- Windowed startup waits on sokol_app: the first frame waits for the
  display link; draw once in `DidFinishLaunching`. `load_font_from_file`
  reads the file per call with no dedupe and no `load_font_from_memory`.
- Rich text in a single label: one label is one text colour today; a styled
  spans API for a filename + path on one row is asked (verify against the
  existing styled-label runs).
- Still open vendor bugs: `tab_container()` renders at screen-absolute
  position, ignoring parent bounds; `toggle_switch()` siblings consume
  extra layout space; `text_input()` requires host-defined
  `InputAction::TextBackspace/Delete/Home/End` enum values.
- E2E: target lookup needs a render checkpoint after cached view
  transitions; property assertions do not parse quoted values; text matching
  does not join adjacent styled spans; E2E/JSON coordinates stop at the
  nearest scroll ancestor; grid-snapped placement can exceed the scrollable
  extent. Text assertions matching clipped rows may be covered by UP-21 —
  re-check before implementing.
- Retained texture components survive a texture-free immediate widget;
  safe retirement of an already-rendered texture is still open. See U4.
- Sokol frame pacing does not honor the requested frame rate. See hanabi #541.
- Virtual lists: metrics mix physical and logical pixels in Adaptive mode;
  tab order follows creation order instead of visual order; no visible-range
  exposure for incremental loading; keyed lists do not preserve viewport and
  focus through updates.
- Keyboard-only focus rings are not exposed. See hanabi #83 family.
- Text-area quirks: line widths are scaled twice at increased zoom; line
  height reads the raw Size value; text areas ignore a custom background.
- Shrink/overflow: small-window sidebar rows shrink below their labels;
  fixed sidebar controls shrink below their children; expanding
  immediate-mode controls can warn before the next layout pass; empty button
  padding and default card rounding.
- Styled labels: bypass ellipsis truncation; weighted runs draw small;
  wrapped labels disagree with their drawing inset.
- Dumps/insets: UI dumps omit computed spacing; immediate plain labels ignore
  the configured text inset; toast sizing and scrollbar layering; tree
  chevrons cannot rely on the current font atlas; nominal font pixels do not
  give browser-equivalent type size; font metadata is duplicated across
  label and layout components; divider hit area and visible thickness share
  one rectangle.
- macOS menu integration; tab keyboard injection bypass; wheel input ignores
  ancestor scrolling and clipping; modal centering mixes physical resolution
  and scaled pixels; escape dismissal needs one owner across temporary
  controls; native resize invalidation needs a drawable before returning to
  AppKit; a post-build phase for actions that replace rendered models; search
  disclosure controls need drawn chevrons; search snippets expose missing
  font fallback and styled-label padding.
- The same file holds ~60 further journey-note items (lines 1641–2729:
  focus restoration, virtualized readers, clipboard/dock/modal edge cases,
  scroll anchoring, text normalization follow-ups) — see the source file;
  not individually ported here.
- U1. Bounded background jobs with cancellation and foreground capacity:
  optional jobs utility returning accepted/rejected/cancelled/completed/
  failed, with bounded queues, priority reservation, nonblocking polling,
  and shutdown that drains must-complete work. See AH-09, hanabi #580/#587.
- U2. File-change subscriptions for asset and document reload: multiple
  roots, owned subscription, bounded queue reporting rescan on dropped
  events, explicit unsupported/startup-failure results.
- U3. A reusable cache with a byte budget and observable ownership: key
  type plus cost function, oversize rejection, eviction behavior, hits /
  misses / evictions / accounted bytes. See hanabi #585.
- U4. Public CPU image decoding and render-thread texture upload: a
  `DecodedImage` owner plus a public texture-from-pixels operation, so
  hosts stop reaching into Metal-specific detail namespaces. Upload half
  overlaps Puzzle's UP-08 mutable upload; decode half is distinct.
- U5. Focus-scoped shortcut routing over the existing input actions: offer
  a chord to the focused control, then its scopes, then the application
  scope; one dispatch per frame. See cartographer shortcut ownership.
- U6. Focus return that survives rebuilt controls and closed scopes: a
  focus-return token with collection/scope/logical-control identity plus a
  host resolver, an explicit fallback, and a nested-overlay stack. The
  modal's token today is a raw entity ID.
- U7. Logical scroll anchors resolved after matching layout readiness:
  opaque item key, position within the item, viewport alignment fraction,
  explicit applied/unavailable/cancelled results; user scrolling cancels.
  See hanabi #30a.
- U8. Read-only selection over a virtualized text source: a text-source
  adapter with stable positions, bounded range reads and source-to-display
  mappings, so selection survives rows leaving the viewport. See hanabi #37.
- U9. Optional text normalization at file and clipboard boundaries:
  byte-stream decoding returning valid UTF-8, the selected encoding and
  malformed-input status, with retained partial code units across chunks.

### Pong — `pong-afterhours/afterhours_gaps.md` (2026-10-25, `e1c959f`)

Pong is the smallest example of how to use afterhours: a 562-line
`main.cpp` plus 426 lines of E2E support, of which ~200 lines are actual
game logic — the rest is scaffolding afterhours could absorb. Bar for
adding any item: would three or more games use it.

- App runner: one call owning window init, dt clamp, letterbox present,
  pause gating, teardown. Replaces most of pong `main()` (~144 lines ->
  ~45). Open design decision: callbacks/lambdas vs subclass-and-override.
  That choice sets the shape of every future game.
- E2E setup helper: one call for parse args, handler registration order,
  runner tick + merge, screenshot capture, results/exit code. Replaces
  pong's `src/e2e_integration.h` (~137 -> ~25). Pieces already exist
  (`parse_e2e_args`, `configure_runner`, `register_all_handlers`); the
  per-game wiring does not.
- Text layout: `draw_text_centered`, `draw_text_right_aligned`,
  `draw_text_with_shadow`. Replaces magic offsets in pong `RenderScore` /
  `RenderFPS` / menu (`GAME_W / 2 - 140`, `-190`, ...). Would have fixed
  pong's FPS-inset and menu-shadow screenshot issues with one-line calls.
  Landed upstream: afterhours `d6c0488`, covered by `text_alignment_test`
  (15/15).
- Input mapping DSL: builder/table for action bindings. Replaces pong
  `get_mapping()` (~57 -> ~20). Keep the syntax readable; it must stay a
  plain mapping underneath.
- Synth beep: `synth::beep(freq, seconds)` with attack/release envelope.
  Replaces pong `make_beep` (~28 -> ~4). Landed upstream: afterhours
  `f58ba61`, covered by `synth_beep_test` (1/1).
- Font with fallback: a font handle that degrades to the default font
  automatically. Replaces pong `draw_game_text` + `font_ready` global
  (~13 -> ~3). Fixed: `font_or_fallback` / `get_active_font` degrade to
  the default font automatically.
- Standard `Transform` / `HasVelocity`: shared components in a common
  header. Replaces pong's structs (~24 -> ~5). Must keep `prev` (pong's
  swept collision uses it), or pong keeps its own `Transform`.
- Letterbox helper — withdrawn, not a gap: resize / scale / pillarbox /
  letterbox are already supported via `window_manager::content_viewport`
  (see afterhours `docs/letterboxing.md`). Pong was re-deriving the
  present dest math instead of calling `content_viewport`. No new helper.
- Input-collector base: an `InputSystem<...>` base that injects the
  collector. Replaces repeated `inpc` + `once()` in pong `ImpulseBall` /
  `ImpulsePaddle` (~12 -> ~4).
- E2E command lambdas: `testing::command("name", handler)`. Replaces
  struct-per-command boilerplate in pong `src/e2e_commands.h` (~289 ->
  ~200). Structs may be clearer in an example; weigh readability before
  adding.
- Suggested order in the source file: text layout helpers (smallest, zero
  design risk), E2E setup helper (biggest per-line win), input mapping
  DSL (densest boilerplate left), App runner (biggest overall win, but
  needs the callbacks-vs-subclass decision first).
- Not filed (explicitly not gaps in the source file): collision, scoring,
  win condition, pause semantics, serve rules. Absorbing them would leave
  the example with nothing to teach.

## Audit triage: obvious defects, 2026-10-10

Deduped from the six 2026-10-06 `todo-*.md` audits (animation-vocabulary, apple-design, break-ui, find-animation-opportunities, improve-animations, review-animations; 1,179 raw items). Only defects verified against current code (`65d5292`) with a local fix are filed here. Items that change a default, add API, or retune taste are held pending decision and are deliberately not filed. Paths are relative to `vendor/afterhours/src/` unless noted. Five WM-local defects went to `todo.md` instead.

### Empty containers divide by zero

Verified 2026-10-26: stepper helpers return 0 on `total==0` (but still assert in debug builds); `button_group` empty-label division is still unguarded.

`button_group` with no labels divides by `labels.size()` (`plugins/ui/imm_controls.h:129,137`); stepper index helpers do `% total` / `total-1` with `total==0` (`plugins/ui/imm_primitives.h:32-38`, SIGFPE / SIZE_MAX). Wanted: early-return/return 0 when empty. Check: empty `button_group` and `total==0` stepper next/prev run without crash and return 0/no-op.

### Progress bars cast NaN to int (UB)

`plugins/ui/imm_value.h:396` clamp passes NaN through, then `:403` does `int(normalized*100)` (circular path `:520` same). Wanted: non-finite input draws 0 and labels "—". Check: `progress(0.f/0.f)` renders empty with no UB under UBSan.

### `tree_view` calls empty config callbacks mid-frame

`plugins/ui/tree_view.h:59-60` invokes `get_id`/`get_label` unchecked; a default `TreeViewConfig` throws `bad_function_call`. Wanted: assert/`log_error` at entry and bail. Check: `tree_view` with an empty config logs once and does not throw.

### Text-unit splitting overruns truncated UTF-8

`plugins/ui/text_units.h:31` does `i += len` unclamped, so a string ending in a truncated sequence (e.g. output of the ellipsis bug below) indexes past the end in later `substr` calls. Wanted: `i = std::min(i + len, s.size())`. Check: splitting `"\xC3"` / a half-emoji yields one replacement unit, no OOB under ASan.

### Paste silently joins lines (newline/tab dropped)

`plugins/ui/text_input/component.h:604` filters `cp >= 32`, so pasting `Line one\nLine two` gives `Line oneLine two` (file paths likewise mangled), while the shared path (`utils.h:~610`) keeps tabs — the two paths disagree. Wanted: map `\n`/`\r\n`/`\t` to one space on the single-line path, one code path only. Check: pasting the two-line string into a text input yields `Line one Line two`.

### External text replacement moves the caret and poisons undo every frame

Host-side per-frame normalization (uppercase/digits-only) hits `plugins/ui/text_input/component.h:117-122` (via the per-frame init_state callback), resetting caret=end each keystroke, leaving a stale selection anchor, and undo restores replaced text. Wanted: on external replace, clamp caret, clear selection, clear undo. Check: typing mid-string with an uppercasing host keeps the caret after the typed char; undo does not resurrect pre-replacement text.

### Slider reports the wrong value four ways

Verified 2026-10-26: (4) percent labels use `std::lround` (command handler + slider-state recompute); (1) keyboard branch, (2) grab offset, (3) NaN/0-width not re-verified.

(1) Enter/Space on a focused slider jumps it to the mouse: `HandleDrags` fires the drag callback on `WidgetPress` (`plugins/ui/systems.h:1243-1248`) and the slider callback reads mouse position (`plugins/ui/imm_value.h:200-201`) — delete the keyboard branch (arrows already work via `HasLeftRightListener`). (2) Grabbing jumps: value maps `(mx-rx)/w` (`:201`) but the 25%-wide handle is drawn at `v*0.75w` (`:219-220`) — store a grab offset and map over `w - handle_w` (handle redesign stays a separate decision). (3) A 0-width track divides to NaN which clamp passes through (`:168`), permanently NaN; an unclamped/NaN `owned_value` (`:161`, ctor `components.h:124`) draws the handle past the track — early-out on `width <= 0`, `isfinite`-guard, clamp on init/read. (4) Percent label truncates (`:45,48,67`: 0.29 → "28%") — use `std::lround`. Check: keyboard Enter leaves the value unchanged; grabbing the handle's left edge doesn't move the value; 0-width then restored slider and `owned_value=1.5/NaN` recover to a finite in-range value; 0.29 labels "29%".

### Modal backdrops are drawn twice

`ModalBackdropRenderSystem` (`plugins/modal.h:983-997`, registered `:1066`) draws a full-alpha rect per stacked modal on top of the presence-faded backdrop div (`:449`), so dimming doubles/compounds and ignores presence fade. Wanted: delete the render system, keep the div. Check: two stacked modals dim the background exactly once at the configured alpha; mid-exit the backdrop fades with presence.

### Drag start blanks the item for a frame and centres the overlay on the cursor

`plugins/ui/systems.h:1868,1900,1907`: drag starts on `just_pressed`, the source hides the same frame and the overlay appears next frame, so a plain click blanks the card; the overlay is placed at `mouse - w/2` (`:1708,1731-1732`) ignoring the grab point. Wanted: arm on press, start on the existing `press_moved`, create the overlay the same frame at `mouse - grab_offset`. Check: click-without-move never blanks the item; grabbing a card's corner keeps that corner under the cursor.

### Fast virtual-list glides blank the current viewport

`plugins/ui/imm_virtual_list.h:234-240`: when the eased span exceeds ~3 viewports the emitted window drops the rows at the current offset, so a fast glide shows an empty viewport. Wanted: always include the window containing the current offset within the same `max_span` bound. Check: glide `scroll_to_bottom` on a 1000-row list — every frame renders the rows intersecting the viewport (no empty frame).

### Ellipsis truncation cuts inside codepoints and emoji clusters

Both ellipsis paths binary-search bytes: immediate `plugins/ui/rendering.h:1024,1036` and the batched copy `:2542` (`display_text :2554`), so narrow labels show a stray `?`/half-emoji before `...`. Wanted: one shared grapheme-safe `ellipsize(...)` snapping to codepoint (preferably grapheme, via `text_units.h`) boundaries, called from both paths. Check: `Wiśniewska-Kowalczyk`, `王秀英の設定`, `👩🏽‍💻 Priya` in a narrow Ellipsis label never split a codepoint/cluster in either renderer.

### Translation glyph loading drops all 4-byte UTF-8 (emoji, CJK Ext-B)

The hand decoder at `plugins/translation.h:288-298` handles only 1–3-byte sequences; a 4-byte lead just advances, so those glyphs never load. Wanted: decode with `GetCodepointNext`. Check: a translation containing an emoji renders the emoji (glyph present), where today it is blank/missing.

### `text_area` ignores editable/readonly/disabled state

Enter inserts a newline with no editable check, undo snapshot, or selection replacement (`plugins/ui/text_input/text_area.h:584` via `utils.h:340`), and the init callback (`text_area.h:121-137`) never copies `config.text_readonly`/`disabled` into state (text_input does, `component.h:127`), so `with_readonly(true)` areas stay editable. Wanted: copy both flags after init; guard + snapshot + `delete_selection` before `insert_newline` (sweep the other edit ops the same way). Check: readonly/disabled text_area rejects Enter and typing; Enter with a selection in an editable area replaces it and is one undo step.

### Toast fade is computed, never rendered — and ignores instant mode

`plugins/toast.h:315-317` writes opacity only if `HasOpacity` already exists, but `schedule()` never adds it, so the lifetime fade silently never draws; the hand-rolled alpha/slide at `:308-310` also has no `is_instant` check anywhere in the file. Wanted: `addComponentIfMissing<HasOpacity>` when applying the fade; snap alpha/slide when instant. Check: a toast visibly fades in its last stretch with no caller-added `HasOpacity`; under instant mode it appears/disappears with no slide.

### Instant-mode `to()` shows the from-value for one frame

`plugins/animation/track.h:130-139,261-269` with the instant landing in `advance()` (`:196-205`): `begin` keeps `start_pos=pos`, so the first rendered frame after an instant `to()` shows the old pose, then lands next tick. Wanted: land immediately in `begin`/`to` when instant. Check: with instant on, `track.to(5)` sampled before any `advance` already returns 5.

### Single-value `on_change` targets the new pose for one frame, then falls back to rest

`plugins/ui_motion.h:243-258,324-325`: a single-value change rule ends back at rest, making the builder a one-frame no-op (known victim: drop-target `on_change{{.scale=0.97f}}`). Wanted: pulse semantics locally in resolve/apply — `to(p.to).then(rest, release)`. Check: a single-value `on_change` visibly reaches its target and returns over the release mode instead of snapping back next frame.

### Text-unit changes restart from the enter pose mid-flight

`plugins/ui/text_unit_motion.h:109-112` always calls `from()`, so a unit changed while still animating snaps to `from_y`/opacity 0 and blinks. Wanted: `to()` from the current value when the unit's track is active; `from()` only for genuinely new units. Check: two rapid text changes 50ms apart keep opacity continuous (no frame at 0 for already-visible units).

### `with_reset` change rules restart their track on every fire

`plugins/ui_motion.h:170-171,248-249,320-321` applies `tr.from(reset_to)` unconditionally, so rapid re-triggers restart from the reset pose instead of continuing. Wanted: apply `reset_to` only when the track is inactive; single-fire behaviour unchanged. Check: firing the same change twice mid-flight does not teleport the value to the reset pose on the second fire.

### Built-in motion presets return `MotionRule` and are silently dropped

`fade_up/fade_in/pop_in/hover_lift/press_squash/slide_in` (`plugins/animation_presets/basic_presets.h:12-40`) return `MotionRule`; `with(T)` (`plugins/ui/component_config.h:664`) stores it as an extension, but `motion_rules()` (`plugins/ui_motion.h:388-392`) only collects `MotionExt`, so `.with(presets::fade_up())` never animates (zero `presets::` callers in WM src today). Wanted: presets return `MotionExt` (or `motion_rules` collects `MotionRule`) — one place, no default change. Check: `.with(presets::fade_up())` on a fresh widget animates y/opacity over its duration; headless test asserts the track is active frame 1.

### `with_letter_spacing(0)` is a no-op

The config merge treats 0 as unset (`plugins/ui/component_config.h:108,1239-1240`, `!= 0.f`), so an explicit zero tracking can never override an inherited one (9 WM call sites currently do nothing). Wanted: `optional<float>`, merge on `has_value`; non-zero behaviour unchanged. Check: child with `with_letter_spacing(0)` under a spaced parent measures/draws with zero extra tracking.

### Sokol backend ignores letter spacing entirely

Measure (`backends/sokol/font_helper.h:71`, memo key hardcodes `1.f` at `:84`) and draw (`backends/sokol/drawing_helpers.h:35`) take spacing as an unnamed parameter, so `with_letter_spacing(4)` is a silent no-op on Metal and layout differs from raylib. Wanted: `fonsSetSpacing` in both, spacing in the memo key. Check: the same label measures and draws wider with spacing 4 than 0 under sokol, matching raylib within a pixel.

### Rotation ignores the configured transform origin

Scale honours `mods.origin` (`plugins/ui/components.h:322`, set by `with_origin`, `component_config.h:659`) but both rotation paths (`plugins/ui/rendering.h:1704-1706,2570-2571`) pivot on the centre. Wanted: rotate about `mods.origin` in both paths; default 0.5/0.5 unchanged. Check: `with_origin(0,0)` + 90° rotation pivots on the top-left corner in both renderers (pixel test).

### `delay()` before any `to()`/`then()` silently does nothing

`plugins/animation/track.h:152-160`: with an empty chain+queue and inactive track, `delay()` falls through with no effect and no diagnostic. Wanted: `log_error` in that branch only. Check: `track.delay(1)` on a fresh track logs an error; `to(...).delay(...)` behaviour is byte-identical.

### Per-unit text motion is silently skipped for wrapped text

`plugins/ui/rendering.h:2683`: `per_unit = !wrapped && ...` falls back to a plain draw with no diagnostic when a `HasTextUnitMotion` label wraps. Wanted: `log_warn` once in that case. Check: a wrapped unit-motion label logs the warning once; unwrapped rendering is unchanged.

### Toggle knob lerps 0.2 per frame and ignores the caller's value

`plugins/ui/imm_controls.h:502`: `animation_progress += (t-p)*0.2f` once per frame — 2× speed at 120Hz, never settles, no instant/pause check; the init callback (`:498`) also never re-reads the caller's `value` and `:605` overwrites it, so external resets desync (WM's ToggleSwitchShowcase hand-writes `animation_progress` to compensate). Wanted: dt-corrected exponential (`1 - pow(0.8, dt*60)`) + settle epsilon + snap when instant + sync from `value` each call, all in the one function; 60Hz feel preserved. Check: time-to-90% matches at 60/120/200fps; setting `value` externally moves the knob next frame; under instant the knob is at target frame 1.

### Caret blink uses a hard-coded frame time and blinks under reduced motion

`plugins/ui/text_input/text_area.h:390` calls `update_blink(state, 0.016f)` (~3Hz blink at 200fps; text_input already uses `ctx.dt` at `component.h:312-313`), and `update_blink` itself (`plugins/ui/text_input/utils.h:161-166`) has no reduced/instant gate.

Verified 2026-10-26: text_input blink advances by `dt`; the text_area `0.016f` call and reduced/instant gate not re-verified.

Wanted: pass `ctx.dt`; return steady-visible when `motion::is_instant()`. Check: blink period in seconds matches at 60/200fps; under reduced/instant the caret is steady.

### Tray key-repeat drops the remainder

`plugins/ui/systems.h:1190` resets `repeat_timer = 0.f` at threshold instead of `repeat_timer -= threshold`, so repeat rate varies with frame rate. Same family as the filed slider-repeat and tetr DAS/ARR entries, different site. Wanted: carry the remainder. Check: holding a tray key for 1.0s fires the same count (±1) at 60 and 200fps.

### Sprite animation drops leftover frame time and uses raw dt

`plugins/texture_manager.h:193-197` resets `frame_time = frame_dur()` instead of carrying the remainder (24fps art plays at ~20fps at 60Hz) and ignores the scaled clock (`scaled_dt` exists, `plugins/animation/store.h:29`). Wanted: subtract-and-carry; advance by scaled dt. Check: 24fps sprite advances 24 frames in 1.0s at 60/120/200fps and freezes under pause/time-scale 0.

### Sokol `get_frame_time` ignores frames the backend itself skipped

The frame callback accumulates/resets `g_frame_elapsed` (`backends/sokol/backend.h:620-625`) but the getter (`:343-351`) returns `sapp_frame_duration()`, so at target-60 on a 120Hz display everything runs half-speed. Wanted: return the accumulated elapsed. Check: static defect verified; runtime check still owed — at target 60/120Hz a 1s timeline completes in 1.0s (needs a 120Hz host, e.g. floatinghotel).

### Particle drag flips velocity sign at low frame rates

`plugins/particles.h:75-76`: explicit-Euler `vel -= vel*drag*dt` reverses velocity when `drag*dt > 1` and decays differently per fps. Wanted: exact `vel *= exp(-drag*dt)`. Check: with drag=10, velocity after 0.5s matches at 20/60/200fps and never changes sign.

### `ease_scroll` glides on under instant/reduced motion

`plugins/ui/components.h:637-663` never checks `is_instant` (the dt-corrected smoothing at `:652-653` and a snap path at `:644` already exist). Wanted: snap `offset = target` when instant — needs the instant flag visible in the ui leaf (ui cannot include `animation/track.h` today; small seam). Non-reduced defaults unchanged. Check: with instant on, wheel scroll lands on target the same frame; with it off, the glide is unchanged.

### No way to disable clipboard operations per field; masked clicks corrupt the caret (fixed)

Fixed: `with_copy/cut/paste_disabled()` opt-outs exist and are enforced; masked click indices convert codepoint→byte.

`plugins/ui/text_input/component.h` and the shared `utils.h` edit path always allowed Copy/Cut/Paste, with no per-field way to opt out; separately, masked click handling stored the masked string's codepoint index as a real byte offset, so clicking in `contraseña` lands inside `ñ` and the next keystroke writes invalid UTF-8. Wanted: opt-in `with_copy_disabled()`, `with_cut_disabled()`, and `with_paste_disabled()` (all allowed by default; masking alone must not change clipboard behavior), enforced on every keyboard and imperative edit path; convert masked codepoint indices to byte offsets. Check: a masked field copies by default; with copy/cut disabled, Cmd+C/X leaves the clipboard and text unchanged; with paste disabled, Cmd+V leaves the text unchanged; clicking after a masked multibyte char then typing produces valid UTF-8 with the char inserted at that codepoint.

### Stale caller indices read out of bounds across immediate containers (fixed)

Fixed: entry/use clamps in dropdown/tab/grid/resolution, with `log_error` on mismatch.

Shrinking the option/tab/label set (or a saved setting from a bigger monitor) indexes unchecked: `navigation_bar` (`plugins/ui/imm_containers.h:306`, `set_current_index` at `plugins/ui/components.h:220` never clamps), `dropdown` (`imm_containers.h:114`, seeded unclamped `:45`), `tab_container` (no clamp at entry, unclamped index returned at `imm_containers.h:436`), `radio_group` (`plugins/ui/imm_controls.h:469`), `grid` (`plugins/ui/grid.h:157` when `col >= col_widths.size()`), saved resolution (`plugins/window_manager.h:393`). Wanted: clamp at entry/use in each, `log_error` on mismatch (grid: fall back to `expand()`; resolution: fall back to `current_index()`). Check: build each with N=3, select last, rebuild with N=1 — no OOB/ASan hit, selection clamps to 0, returned index is in range.

### Text measurement memo: UB on bad sizes, hash-only hits return wrong sizes (fixed)

Fixed: `quantise` guards non-finite sizes; lookup verifies the stored key, not just the hash.

`src/measure_memo.h:65` casts `size*64.f` to `uint64_t` (UB for negative/NaN font sizes from bad scale math), and lookup returns on hash alone (`:73`), so a collision serves another string's measured size. Adjacent to the fixed wrap-memo entry, which covers keys/generations, not this. Wanted: guard `!(size > 0)`, verify the stored text (or a second hash) on hit. Check: measuring at size NaN/-1 returns 0 without UB; two engineered colliding strings each measure to their own width.

### Arena exhaustion emits a text command with a null string (fixed)

Fixed: null allocation logs `log_arena_exhausted` and skips the command.

`plugins/ui/render_primitives.h:440` may get `nullptr` from `create_array_uninitialized`, yet the command is still emitted with `text = text_copy` (`:458`) and drawing calls strlen on null. Wanted: skip the command and `log_error` when allocation fails. Check: exhaust the arena with a 50KB label — no null deref, an error is logged once.

### Translation lookup throws on translator typos and missing English (fixed)

Fixed: format failures are caught and logged; missing English falls back instead of throwing.

`plugins/translation.h:100` lets `fmt::vformat` escape on a malformed format/missing param, and `:137` does `translations.at(Language::English)` which throws when the map has no English. Wanted: catch, `log_error` with the key, return the raw string / empty fallback. Check: `"{count} item{s"` and a no-English map render the raw text and log, no exception escapes UI build.

### Theme files bypass the Builder clamps (nan/0/5 accepted) (fixed)

Fixed: loader rejects non-finite values and applies per-field Builder clamps.

`plugins/ui/theme_io.h:242` assigns parsed floats directly (`stof` accepts nan/inf at `:132`), so `ui_scale = 0`, `disabled_opacity = 5`, `roundness = nan` load verbatim. Wanted: reject non-finite values and apply the per-field Builder clamps on load. Check: loading that theme yields clamped finite values (scale > 0, opacity ≤ 1) and logs the rejected fields.

### Layout inspector queries the wrong collection (never finds UI) (fixed)

Fixed: lookup via `getEntityForID`; panel uses `screen_width`/`screen_height`.

`plugins/ui/layout_inspector.h:69` runs a default `EntityQuery` but UI entities live in `UICollectionHolder`, so every pick reports "Component not found"; `:94` also reads nonexistent `context->screen_bounds`. Wanted: look up via `getEntityForID`, use `screen_width`/`screen_height`. Check: picking any visible widget in the inspector shows that component.

## UI, layout and validation

### Animation sequences ignore the first segment easing

Fixed. `AnimHandle::sequence()` initialized the target and duration but assumed the existing easing was suitable. Fresh tracks used Linear; reused tracks inherited their last easing. It now copies the first segment's easing too. At 0.5s the WM scale sequence reaches 1.118056 instead of 0.958333. Tests cover fresh/replayed tracks, mixed-easing loops and appended sequences; WM uses `.sequence()`.

### Text-area scrolling, focus targets and scaled auto-grow padding

Idle wheel scrolling is fixed; unchanged rebuilds no longer reveal the caret. The rest closed with the text_area parity pass: focusing the returned wrapper focuses the field (parent-focus acceptance, verified by E2E 355 using `focus_ui` on the wrapper); auto-grow now resolves both the line height and the h720 vertical padding at the current resolution (five 30px rows at 1080p get their 162px). Floatinghotel's pixel-line-height workaround is no longer needed.

### Convenience dialogs do not expose presentation configuration

`modal::confirm`, `confirm_danger`, `fyi`, `info`, and `prompt` hardcode presentation. WM's `DialogPresentation.h` edits returned descendants, depending on internal names/order. Expose font, dimensions, body/actions, padding and border configuration while retaining native modal behavior.

### Menu dismissal, disabled focus targets and presentation options

Outside press/Escape, opener restoration and disabled keyboard traversal are fixed. Text padding/shortcut style remain unexposed, and disabled rows can pass pointer presses to underlying controls. WM offsets labels and adds transparent shields. Test disabled-row hit ownership as well as presentation.

### Text-input focus origin and generic SelectOnFocus conflict

Native inputs select all on keyboard focus. Generic `with_select_on_focus(true)` synthesizes a click and clears that selection. Pointer focus observed a frame later can also look like keyboard focus after just-pressed state clears. WM removes the generic flag. Retain focus origin across frames; test click-away/back typing and keyboard selection.

### Dropdowns have no visible-row limit or scrolling configuration

Available-space sizing, scrolling and keyboard reveal are fixed. Only an optional caller-specified visible-row cap remains; verify all options remain reachable.

### Partial rounded outlines ignore corner masks

Raylib rounded fills honor corner bits; rounded outlines round all four. `RoundedCorners::top_round` also rounds bottom-right. Make fill/outline masks agree and correct the helper; retain `example_borders` partial-corner fixtures.

### Disabled controls depend on having a label component

Pointer filtering and `HandleClicks` inspect disabled state only with `HasLabel`. Controls made from child labels remain clickable. WM removes the unavailable action's listener and guards it. Test disabled behavior on the parent with and without direct text.

### Drag previews omit styling and viewport hit testing needs review

Composite preview styling is fixed by drawing the source subtree with restored geometry, clips and opacity. Still open: `HandleDragGroups` uses unscrolled child rectangles and ignores viewport bounds. A click on visible DB schema moved Design mockups. WM pages three rows and translates indices. Test continuous scrolling, clipped cards and final-row reachability using rendered coordinates.

### Native tree rows expose only a label callback

`TreeViewConfig` has no accessory/row renderer. WM walks descendants to replace textual disclosure marks and add icons/guides/size columns. Expose a supported renderer without child-order assumptions; retain native selection, expansion and keyboard behavior.

### Slider keyboard repeat depends on frame frequency

`HandleLeftRight` calls held listeners every update; a two-frame press changes 100% to 98%, and faster frames accelerate a hold. WM wraps callbacks with `pressed_or_repeat`. Use elapsed-time pacing with initial delay; verify exact steps and holds at multiple rates.

### Gesture backend cannot report hardware capability

No input means either idle or unsupported hardware. WM reports compiled macOS support separately from unknown device capability. Add a portable availability result before claiming hardware support.

### Styled labels cannot configure line spacing

`draw_runs_in_rect` uses measured Ag height and ignores the text-area setting. Share a styled-label line-height option between measurement and drawing; test mixed sizes, wrapping and resize.

### Nested scroll decorations escape ancestor clips

Rows clip correctly, but `HasScrollView` backgrounds/borders and `RenderScrollbars` bypass ancestor intersection. `scroll_clip_bug` uses an inner viewport 1.5× the outer height. Clip decorations and scrollbars against ancestors without altering viewport geometry.

### E2E typed input queues UTF-8 bytes instead of Unicode codepoints

`HandleTypeCommand` queues chars, so signed bytes C3 A9 disappear and café becomes caf. Decode once into integer codepoints. WM's preset proves storage/caret handling, not Unicode typing. Test multibyte input, invalid sequences and subsequent ASCII.

### Batched text overflow lacks clipping and debug parity

Batched Clip lacks its own scissor; Ellipsis warns before intentional truncation; overflow debug primitives are absent. Keep `text_overflow` 150×40/90×34 fixtures. Add own-label clipping, suppress intended truncation warnings and match immediate debug output. Explicit text insets were fixed separately.

### Pagination indices and icon-row container configuration

Numbered page i+1 is used as a zero-based index; Previous subtracts twice. `icon_row` inherits config and loses absolute placement, gap and grid flags. WM remaps clicks and uses a wrapper. Fix index boundaries and preserve container configuration; test first/last/Previous.

### Tooltip presentation is hardcoded

Font inheritance and accurate measured wrapping/placement were fixed in the default-theme pass. Caller control of font size, padding and trigger gap is done: `with_tooltip_font_size`, `with_tooltip_padding` and `with_tooltip_gap` on ComponentConfig feed HasTooltip/TooltipState and RenderTooltip (defaults unchanged: styling font, 8 padding, 4 gap). Border-only guides also need recognized renderability without transparent HasColor.

Verified 2026-10-26: caller control is done (APIs exist); border-only guide renderability not directly re-verified (may be covered by the nine-slice fix).

### A div's own label ignores the container alignment properties

`align_items`/`justify_content` position a div's *children*; its own label is not a child, so `div(...).with_label(...).with_align_items(Center).with_justify_content(Center)` still draws the label at the box's left edge (vertically at its top), with no warning. The only lever is `with_alignment` (text alignment) plus padding/inset, which is undiscoverable from the container API authors naturally reach for. Found building SmallComponentsLab: pane labels sat flush against a divider line and value-pill text crowded the pill's left edge until both switched to text alignment. Either make the flex alignment properties apply to a leaf label, or have helpers that render a label (value_pill now centres its text by default) absorb the difference. Related: the per-label inset work in the hanabi #85 family.

### Cross-axis Stretch does not participate in native sizing

`AlignItems::Stretch` acts only like FlexStart in positioning. `children()` explicitly requests content size; `expand()` fills independently. Define unspecified cross-axis sizing and apply it during size calculation; do not relabel content sizing as CSS auto.

### Checkbox external state is treated as initialization only

Fixed: checkbox reads the supplied boolean before processing input on every call. The old code assumed retained state owned the value and overwrote app resets. External changes update disabled controls too and do not report a click; pending input toggles the supplied value. WM’s checkbox, modal and circle demos no longer write internal state.

### Chart styling and axis-domain controls

`line_chart.h` fixes stroke at 2px, uses data-only bounds and always shows hover values. Constant/single-value axes repeat endpoints. WM draws markers/readouts/budget lines and labels out-of-range thresholds. Expose stroke, hover visibility and explicit/expanded domains; test empty/constant/negative/live datasets.

### Auto-text fallback differs by rendering backend

Raylib UI_WHITE is #F5F5F5, not #FFFFFF. Against #737373 its fallbacks yield 4.35:1 and 4.43:1; true white yields 4.74:1. Use backend-independent fallback colors and test near the 4.5:1 threshold.

### Contrast validation resolves a different foreground than rendering

`ValidateComponentContrast` prefers background_hint before explicit_text_color; rendering reverses that precedence. Share foreground resolution, including disabled state. The explicit-red auto-text fixture must validate the color actually drawn.

### Capture runner: multiple resolutions in one process

The headless screenshot runner crashes on the second resolution in `invalidate_entity_slot_if_any`; separate invocations work. Repro: `--headless-screenshots --screen example_borders --resolution 720p,1080p`. Ownership between WM reset and library lifetime is unresolved; this is unrelated to cascade deletion.

Reproduced on Afterhours `4f72c1ca` with all six screens in the mixer and folded-log pass, including four existing game menus. Run `nice -n 10 ./output/ui_tester.exe --headless-screenshots /tmp/wm-res --screen folded_log_lab --resolution 480p,1080p --capture-frames 15`. The first PNG succeeds. On the second resolution, `reset_screen_state` calls `EntityHelper::cleanup` → `merge_entity_arrays` → `invalidate_entity_slot_if_any` (`entity_collection.h:405`, out-of-range slot 30). The same run with `mixer_form_lab` reports slot 75. Check collection ownership across shutdown and singleton registration before changing the assertion. Close when both PNGs match separate-process captures in either order.

### Absolute horizontal positions resolve against screen height

At the reviewed pin, `component_init.h` resolves both translate axes with screen height: w1280(1047) becomes 589px at 1280×720. WM uses explicitly scaled pixels. Verify axis/unit semantics at multiple aspect ratios before changing them.

### Uniform solid borders ignore requested thickness

Fixed: uniform borders resolve their requested width and draw inward in both renderers. The old branch assumed a generic outline respected border configuration; it drew fixed 1px or 3px strokes. Pixel tests cover scaling, fractional and oversized widths, transparency, and square/rounded/mixed corners. Focus rings retain their outward outlines.

Remaining: Raylib and Metal fills map corner bits differently. Borders now follow each backend’s existing fill order. Standardize the mapping with a migration for callers; assuming the comments matched Raylib’s actual argument order produced detached corners.

### Slider state does not follow external model changes

Retained `HasSliderState` overwrites external values after initialization. Sports uses per-tab IDs plus synchronization. Decide controlled-value semantics; verify Reset/tab changes, labels, knob position and subsequent drag/key edits.

### Grid rounding in content-sized columns

Intrinsic size sums unrounded gaps, then placement snaps accumulated positions. Six 28px profiler rows with 6px gaps overflowed a 498px content box by 16px at 1080p. WM uses expand(). Reconcile size and placement arithmetic with a measured regression.

### E2E focus-state isolation

`UIContext::reset()` retains `has_interacted`, while `focus_element` does not count as interaction. Alone/batch screenshots differ. WM clears capture state and explicitly sends Tab in focus tests. Define a common test-reset contract without clearing ordinary interaction history every screen change. AIM also had a 17×17 disabled-maximize fill difference between isolated and batch capture.

### Validation and checkbox follow-ups

Fixed: minimum click/drag bounds validation, UI-collection marker cleanup, and overlay placement before frame completion. The faulty assumptions were that exposing a flag registered its validator and that UI children lived in the default collection. Both collection modes pass; try `touch_targets` for thresholds and correction/cleanup.

Fixed: native checkbox marks now use drawn strokes in both renderers. A V glyph was assumed to be a checkmark across fonts. The checkbox also inherited its row’s left alignment and lost the caller’s text color role and inset; the indicator now receives those settings explicitly. WM uses the native mark, with custom text and empty overrides retained.

### Text measurement and rendering use different font inputs

Autolayout uses widget.font_name and spacing 1; rendering resolves weight and `1 + letter_spacing`. The assumption of a shared descriptor was wrong. Resolve actual family variant, size, spacing and wrapping once; test Dim::Text and styled/wrapped bounds against drawing. Source-confirmed; native regression still needed. One measured instance (2026-10-04, TabContainerShowcase at 720p): a tab frozen at its `Dim::Text` floor is 220px wide; its drawn label spans 216px with 2px gaps, where the floor charges 5px of text inset per side. Autolayout measured that label at 210px or less. Ellipsized narrow tabs draw with 0-1px gaps at the tab edge. Every tab still ends inside its bar.

### Glyph coverage answers were placeholders, and the wrap memo key was too small

Fixed: raylib's `font_has_glyph` trusted the glyph array, but `LoadFontData` inserts an entry for every requested codepoint, pointing absent ones at glyph 0's blank, so `↵`/`↑`/`✓` in Atkinson reported covered while drawing nothing, and `warn_on_missing_glyphs` stayed silent for them. Both backends now record the face's cmap at load (`src/font_coverage.h`) and the query answers from it (raylib: cmap ∩ loaded set; sokol: cmap, since fontstash loads the whole face). `FontManager::has_glyph` / `missing_codepoints` expose it. Found building TextCacheLab, whose coverage panel printed "covered" next to blank glyphs.

Fixed: `wrap_memo::key_for` keyed only on runs + width, so the same styled text at another font size, face or spacing was served the first wrap's line breaks; neither memo's clear was ever called, so a font reload kept stale measurements indefinitely. The key now covers face/size/spacing, entries die with `measure_memo`'s generation, and `FontManager::load_font` on an existing name invalidates both memos and the shared `TextMeasureCache`. Styled runs also take their x offsets from the joined line's measurement (`detail::text_run_offsets`) instead of summing per-run widths, which drifted a spacing at every colour boundary (hanabi #62). Tests: `text_memo_test`, `font_atlas_measure_test`; demo: TextCacheLab (WM E2E 356). Still open from this family: the full `PreparedText` redesign in docs/architecture.md, text-landing geometry (hanabi #51) and self-reported laid-out size (#286/#68).

### Virtual list re-measured every row, and an unbuilt frame reset scroll offsets

Fixed: the measured `virtual_list` summed every row's height on every build, and `height_of` is the expensive call (it wraps text). Heights and their prefix now live on the list entity (`HasVirtualListIndex`); `height_of` is asked once per row until `invalidate_virtual_rows` marks a range, and `prepend_virtual_rows` holds the viewport on the same row when older content arrives above it. `HasScrollView` also gained `scroll_to_bottom` / `scroll_to_top` (plus the left/right pair), which move offset, target and last_eased in one call.

Fixed (hanabi #163): `MeasureScrollViews` measured every scroll view every frame, including ones whose screen was not built that frame. Children are cleared for all widgets each frame, so the unbuilt view measured as empty and the clamp reset its offset to the top. The measure now skips a view that has no children and a prior measurement. Tradeoff, recorded: a view emptied while visible keeps its offset until it has children again. Tests: `virtual_list_test`, `scroll_anchor_test`; demo: VirtualListHeightsLab (WM E2E 357).

### Atlases alone do not reduce submitted draws in the measured screens

Cozy Cafe stayed at 66 draws/68 binds and Images at 59/61 after packing. Sharing a texture does not merge commands separated by render state. Attribute texture/scissor/shader/layer boundaries before coalescing; preserve painter order. Counts are driver measurements, not proof of a broken atlas API. See [performance](performance.md).

### Menu rows had no checked or radio state, and long menus ran off screen

Fixed: `MenuItem` gained `mark` (`MenuMark::Check` / `Radio`) plus `checked`, with `MenuItem::check` / `MenuItem::radio` factories; fields append after the existing four, so aggregate initializers keep compiling. A menu with any marked item reserves a mark column (`text_inset` on every row, labels left-aligned), and checked items draw a native check or dot in it. State stays caller-owned: choosing an item returns its index as before, and the next frame's items carry the new `checked` values. Long menus now bound their panel height to the roomier side of the anchor and scroll the rest (`Overflow::Scroll` on the tray, the same shape as the dropdown tray; focus reveal follows keyboard selection). Row accessories (shortcut, mark, disabled fill) became children of the row so the scroll measurement, which sums the list's own children, stops double-counting them; the disabled fill is the row's background draw. Tests: `menu_test` (marks, mark column, bounded scroll); demo: ContextMenuLab view/recent menus (WM E2E 361). Wordproc can migrate its popup bodies to `menu_list` once it bumps.

Still open: menu labels draw flush at the row edge (button padding positions children, not the label), so the tray focus ring strokes over the first glyph of a focused row. ContextMenuLab compensates with a post-hoc `text_x_offset` on its rows; a library fix (labels honoring the row's resolved left padding when left-aligned) would move every existing menu's labels and needs its own decision.

### Rounded parent corners do not clip children to the curve

`HasClipChildren` uses rectangular scissors; parent radius changes fill only. Optional rounded masks need explicit nested/backend semantics. Keep rectangular clipping fast. This is a deferred capability, separate from partial outlines and scroll-decoration clipping.

### Hot keeps tracking the pointer during a drag: fixed

Noted while dragging a channel slider in the colour swatch editor (2026-10-04). `ResolveHitTarget` now keeps `hot_id` on the already active element while the left button is down, and the legacy `active_if_mouse_inside` helper follows the same rule. Crossing other widgets during a press or drag no longer moves hover styling or pointer-focus follow to them. The release frame is not locked because `left_down` is false there, so release-mode clicks still use the real pointer position: releasing outside cancels, and releasing back inside completes. Coverage: `hit_priority_test` held-press and release-position cases; WM E2E 362/364 plus menu, slider, scrollbar, drag-drop and tab-focus scripts pass.

### Overflow mode changes retain scroll state (fixed)

Fixed: `component_init.h` removes a config-owned `HasScrollView` on mode change; manually installed state is preserved.

`component_init.h` adds `HasScrollView` but does not remove it on Auto/Scroll → Hidden/Visible. In `adaptive_scaling`, zoom 300%, scroll, then return to 50% leaves a scrollbar. WM removes stale state. Define config-owned cleanup without deleting manually installed state; test transitions and clamping.

### Declarative animation timing depends on frame rate (fixed)

Fixed (stale): `apply_animations()` is gone — the declarative system was replaced by `motion`; re-verify against `motion::Track` if the concern recurs.

`apply_animations()` clamps dt to 5ms, so 60 frames advance only 0.3s. The assumption that clamping prevents stalls breaks ordinary durations. Consume the full elapsed time, using bounded substeps if needed; compare 60/120/240Hz.

### Declarative triggers share one track per property (fixed)

Fixed (stale): the old trigger/track system is gone — replaced by `motion`; re-verify against `motion::Track` if the concern recurs.

Hover and click definitions share one property track and `triggered` bit; an inactive definition can reverse the active one. WM uses separate properties. Define composition or precedence and test concurrent triggers and interruption.

### Bracket decorations add padding to an already padded rectangle (fixed)

Fixed: `with_brackets` accounts for padding and border (`ui_decorators.h`), so brackets sit at the visual outer edge.

`with_brackets` expands a rectangle that already includes padding. WM moves padding to a child. Use one bounds contract for paint, decoration and interaction; test a padded filled panel.

### Dashed polylines can stop advancing at fractional boundaries (fixed)

At 1024x768, dash 8/gap 5.6 produced a 1.9073486e-6 run at travelled 68 that could not change either float accumulator. `polyline::draw_dashed` now snaps to the pattern boundary when a run moves neither accumulator, so progress is guaranteed; WM no longer quantizes dash/gap/phase. Regression coverage in `polyline_test` plus a 540-combination marquee fuzz.

### Bare nine-slice borders do not enter native rendering (fixed)

Fixed: the `rendering.h` renderability gates recognize `HasNineSliceBorder` directly; border-only divs render.

The renderability gates in `rendering.h` omit `HasNineSliceBorder`; border-only divs remain blank. Transparent `HasColor` is WM's workaround. Recognize border visuals directly in both renderers; assert pixels, not only layout.

### Configuration-owned skip-tabbing flags persist after being disabled — fixed

`apply_flags` treated config and manual skip-tabbing as the same permanent tag, leaving re-enabled pagination arrows outside `focused_ids`. Config now updates `UIComponent::skip_when_tabbing` every frame; `SkipWhenTabbing` remains independently owned by app/tray code. Forward/backward traversal and overlapping manual tags are covered. WM no longer removes the tag.

## Other consumer requests

- Wordproc needs access-key underlines on individual characters.
- E2E packs register per SystemManager. A missing pack times out with a named diagnostic;
  automatic live-manager registries and first-tick registration were rejected for lifecycle/order cost.
- `wait` resolves at the simulation batch boundary; keep `sim_steps` small when needed.
- Puzzle's CPU image generation/conversion/sampling remains a wrapper candidate.
  Raw RGBA capture is implemented. Mutable upload UP-08 awaits consumer implementation.
  GIF encoding and node rules remain application-owned.
- Custom-color lint could catch accidental theme bypass.
- Puzzle cleanup enumerates child types. Declared ownership may avoid omissions, but
  non-owning links, cycles, undo and recycled handles need a design. Cascade-delete
  work remains unstarted.
- Tab follows allocation order. Stable cleanup prevents reshuffling but does not
  define tree order or a caller override.
- Virtual lists retain one leading spacer div; removing it needs layout-offset support.
  No measured performance reason to change it.
- Slider knob compression, crowded tab labels and hard character breaks for long
  words remain low-priority follow-ups. Wrap currently needs explicit font size.
- UP-07 accessibility semantics and UP-08 mutable textures await consumer-led upstreaming.
  Sound-feedback hooks and periodic timers remain skipped. Wider charts follow profiler needs.
- Historical Sokol alpha, theme inheritance, empty `gen_first_enforce`, switch-during-iteration,
  font-weight diagnostics and common E2E CLI requests remain in [todo.md](../todo.md).

Do not remove consumer workarounds merely because a similar feature exists. Hanabi's
atlas and keyboard-focus policies need consumer-specific checks. Query early-outs,
variable-row virtualization, right-click injection, viewport transforms, tooltips,
grids and native modal dismissal already exist; old missing-feature claims are stale.

## Tetr input gaps, 2026-10-10

Found while bumping tetr-afterhours to `65d5292`. Consumer paths are in `tetr-afterhours/src/`.

### No per-action query keyed by the game's enum

The input collector exposes only `inputs()`, `inputs_pressed()` and `inputs_pressed_repeat()` as vectors of `ActionDone` with an `int` action, and the mapping is `std::map<int, ValidInputs>`. Every consumer writes the same scan: tetr's `held_actions()` in `systems.h`, plus `to_int`/`from_int` casts in `main.cpp`. Wanted: `input::is_held(Action)` / `is_pressed(Action)` templated on the consumer's enum, and a mapping keyed by that enum. Check: tetr deletes `held_actions()`, `to_int` and `from_int` with no behaviour change, and a held action on any gamepad counts as held.

### Hold-to-repeat needs a delay and a rate, on every device

`inputs_pressed_repeat` follows OS key repeat (about 500 ms before the first repeat), and gamepad buttons never repeat. Tetr therefore gates Move, Rotate and Drop with its own `RepeatGate` timers, which add a second problem: a fresh press can wait up to one period before it acts. Same root as the slider-repeat entry above. Wanted: a per-action repeat with a caller-set initial delay and rate (Tetris DAS/ARR) that fires on the press frame, paced by elapsed time, and covers keys, buttons and axes. Check: tetr's three `RepeatGate`s go away, the press frame moves the piece, and a hold repeats at the configured rate at 60 and 200 fps.

### `distance_sq` is missing on the raylib path

`developer.h` defines `afterhours::distance_sq` only for its fallback `MyVec2`, so raylib consumers keep their own copy (tetr `main.cpp`). Wanted: the same helper for `Vector2Type` under `AFTER_HOURS_USE_RAYLIB`. Check: tetr deletes its copy and still builds.

## Consumer gap refresh, 2026-09-13

Compared with afterhours `d90db15`; source review only. UP-13/14/15/16 later landed.

### UP-17: Report incomplete fontstash measurements and avoid caching them

Sokol measurement formerly packed glyphs and silently skipped advances when the atlas filled, poisoning both caches. Hanabi's `src/util/atlas_guard.h` cannot detect every plausible partial width. `c93e10e` fixes measurement with atlas-independent `fonsTextAdvance`; the six-check failing regression now passes. No new cache or public result type was needed.

Fallback drawing and automatic recovery are implemented for the sokol backend: loaded faces fall back to each other in load order, and the `FONS_ATLAS_FULL` callback expands the atlas (cap 4096) so the retry draws. Hanabi's guard is removable on bump to this version (the removal itself is Hanabi's). Still open: raylib fallback drawing (needs per-codepoint run splitting in `draw_text_ex`), and a visible placeholder for codepoints no loaded face covers. See [measurement evidence](../vendor/afterhours/docs/font-atlas-measurement.md).

### UP-19: Quoted E2E arguments fixed

`assert_ui file_header_label "text=a-small.cpp  +1  (new file)"` failed because generic commands split on whitespace while built-ins used separate quote rules. I assumed quoting worked across commands.

A shared reader now handles quoted arguments, escaped quotes/backslashes and empty values. Free-text commands preserve unquoted input. Malformed quotes fail with a line number. Tests reproduce Floatinghotel's assertion through the actual handler and check batch error isolation.

On Floatinghotel's next library bump, remove its second parse with `std::quoted` in `HandleShowToast`, `HandleNativeMenuAction` and `HandleExpectReviewExport` (`src/ecs/e2e_command_handlers.h`). Arguments now arrive decoded; parsing them again truncates multiword values. Its separate pinned checkout is unchanged.

### UP-22: Font tiers follow the selected scaling mode

Tiers were converted to `h720` too early, losing their logical pixel size. The assumption was that resolution scaling and UI zoom were interchangeable. A `Size` now retains the Adaptive pixel value so config copies, layout and both renderers resolve the same size. Explicit screen-relative sizes keep their meaning.

Config measurement now uses the selected mode, and text-area wrapping uses the same font size and mode as its line labels. Tests cover all tiers, window heights, zoom levels, overrides and both renderers. Try the blue **80px** sample in **Adaptive Scaling**; it now uses `FontSize::Medium` instead of manual font scaling.

### UP-18: Actual Cmd/Super injection — implemented

Cmd was incorrectly treated as Ctrl, and the handler ignored Super. Hanabi accepted Ctrl to work around this, masking physical-modifier differences. Cmd/Super/Win/Meta now inject Super; Ctrl stays distinct. Reset, skip and timeout also clear held keys. `e2e_key_command_test` covers aliases, combined chords, release and cancellation. Hanabi's workaround remains consumer-owned.

### UP-20: Image and sprite tint configuration implemented

Kart used custom Raylib drawing for driver colors because native images always drew with a fixed tint. I had assumed recoloring was baked into assets. That also hid a second issue: Raylib's `UI_WHITE` is off-white, so even untinted images were slightly darkened.

`with_image_tint(Color)` now covers images, atlas sprites, image buttons and configured textures in both renderers. Tint alpha combines with widget and ancestor opacity; omitting the option restores neutral white on reused widgets. Pixel tests cover RGB multiplication, source rectangles, opacity and reset. Try **Images → Tint images** in WM.

### UP-21: Clip-aware E2E text visibility implemented

Immediate rendering registered labels against the window alone; styled runs could also register separately and bypass the parent label's visibility. The assumption was that submitting text meant the user could see it. Both renderers now register the composed label against the same ancestor clips, including text offsets and scissor rounding.

`expect_text` accepts partial label bounds; `expect_text_fully_visible` requires full bounds. `assert_ui name text="..."` checks existence/value independently. Pixel tests cover nested clips, scroll offsets and styled labels in both renderers. WM's scroll-clip test also checks an offscreen row's value without calling it visible.

## Pseudo-locale screenshot audit, 2026-09-27

Screenshot pass over PseudoLocaleLab (Off / DoubleWords / RtlWords ×
1280×720, 900×600, 1600×900, scrolled feed, composer post + confirm).
Full report: [layout_qa/pseudo_locale_lab_layout_qa.md](layout_qa/pseudo_locale_lab_layout_qa.md).

Fixed: the RtlWords default alignment flipped every unpinned label to
Right, including buttons — a centred control label is centred in any
direction, so RTL buttons hugged the right edge and clipped (`Confirm`,
`Post`, `Home`). Library footgun, not a demo preference: only the Div
default flips now. Test: `rtl_button_labels_stay_centred`.

Fixed (library): glyphs fragmented and faded at sub-1.0 UI scale. Clean
at scale 1.0 and 1.25; at 0.9 small text broke up, at 0.5 some labels
were barely fragments — on every screen, not just the lab. Cause: the
raylib font loaders set `TEXTURE_FILTER_BILINEAR` and never generated
mipmaps, so a glyph rasterized at 96px and drawn at 10px was a ~10x
downscale sampled from four texels, and thin strokes fell between
them. `prepare_font_texture` (backends/raylib/font_helper.h) now
generates mipmaps and selects trilinear filtering (bilinear fallback
when mipmaps fail) at all three load sites. Verified by recapture:
the lab at 640×360 and the buttons screen at 900×600 are fully
legible; the buttons screen's apparent line overlaps were the same
fragmentation.

Fixed (library): doubled pseudo-locale text was not supported, only
spilled. `TextOverflow::Clip` is documented as "text is clipped at
container boundary" and is the default, but neither renderer scissored
a label to its own box -- only ancestor scroll/clip rects were
honoured. A doubled label therefore drew straight over its neighbours:
nav labels ran across the top bar, the profile name spilled out of its
button, initials spilled out of their circle, sidebar rows ran under
the feed, and a counts label was cut by the scroll container instead
of its own box. Both renderers now scissor a label's draw to its box,
intersected with the ancestor clip and with that clip restored
afterwards (rotated labels exempt: an axis-aligned scissor would cut
their corners). Follow-up from a second screenshot: the clip sliced
wrapped lines mid-glyph at the box's bottom edge, so wrapped/multiline
draws (both renderers, plain and styled runs) now drop a line that
does not fully fit instead of drawing it, and the lab's single-line
controls and labels use `TextOverflow::Ellipsis`, so truncation reads
as `Confirm Con...` rather than a sliced glyph. An earlier pass
instead exempted the lab's data labels from the transform; that was
reverted by request -- everything doubles, and is supported. Tests:
`label_clip_test` (own-box scissor, ancestor restore, line-drop),
E2E 358 (posting in DoubleWords mode asserts the new post doubles
like every other label).

Also added (library, unused by the lab): a per-label opt-out,
`ComponentConfig::with_pseudo_locale_exempt()`, skipping the
transform, the span transform and RTL mirroring for one component
(same treatment as the unit-motion exemption, including the config
merge). Test: `exempt_labels_skip_the_transform_and_mirroring`.

Fixed (library): RTL mirroring now swaps layout order, not just
text. Flow rows reversed and padding swapped, but an absolutely
positioned element kept its LTR anchor, so whole columns never moved
-- real RTL interfaces (the user's Facebook-in-Arabic screenshots)
mirror the page: nav column and sponsored column trade sides.
Autolayout now anchors an absolute child from the other side of its
parent's content box when the child participates in mirroring
(`UIComponent::rtl_mirrored`, set in apply_layout from the same
predicate as the padding swap; exempt components keep their anchor).
Per-level mirroring composes into an exact whole-window mirror --
verified by pixel measurement (frame 32..1259 -> 20..1247) and in the
lab: nav sidebar stands on the right, requests/contacts on the left,
composer Post button on the left, profile cluster on the left. One
demo fix fell out: the brand label pinned `TextAlignment::Left`, so
its text sat at the mirrored box's left edge under the search field;
unpinned, it flips with the box. Test:
`rtl_mirroring_moves_absolute_children_to_the_other_side`.

Fixed (demo): the doubled `Request confirmed` status wrapped to two
lines and crowded the next request row. It now uses
`TextOverflow::Ellipsis`, so it stays on its line at any length.

By design, not bugs: fixed-size buttons and rows clip or spill doubled
copy (that is the stress working), right-sidebar avatars and the
Confirm/Delete pair keep their absolute positions in RTL (absolutes are
not mirrored; flow rows are), and the search/composer placeholders stay
untransformed (field text is exempt).

## Scrollbars over modal overlays — fixed

I assumed modal layers covered every background visual and modal input gates covered every control. Scrollbars instead drew in a final pass above all layers; wheel and thumb handlers bypassed the input gate, including text-area wheel input.

Scrollbars now draw after their layer's content, before higher layers, respecting ancestor clipping and opacity. Wheel input obeys the existing gate, and blocked thumb drags cancel. Regression tests cover both renderers, stacked layers, wheel input, drag cancellation and text areas.

Try **Tools → scrollbar_layer_repro → Open dialog**: the bar stays behind the dialog, background scrolling is blocked, and scrolling resumes after closing.

## Tiling / dockable workspaces (Trellis) — local plugin ready to integrate

Afterhours has no first-class dockable tiling workspace: no layout tree,
camera/zoom navigation, drag-to-dock, tab groups, or floating layer. Apps
that need IDE/desktop-style panels (hanabi, wordproc, floatinghotel) each
hand-roll splits and drags today.

**A working plugin file already exists locally in wm** and would like to be
integrated once reviewed/tested — no afterhours changes were made to build it:

- `src/systems/screens/trellis/DockWorkspace.h` — single-header engine on
  public APIs only (`<afterhours/ah.h>` immediate UI + `ctx.mouse`): layout
  tree (Split/Tabs/Leaf) + floating layer, rect solver, animated camera
  (frame/overview/step-out/back-forward/zoom-to-pointer), drag-to-dock with
  live previews (edge = split, center = tabify, workspace edge = dock to
  root, free drop = float), divider resizing, double-click framing,
  semantic-zoom tiles, spatial history, serializable document.
- Four complete demo apps prove it end to end: `TrellisPaint.h`,
  `TrellisIde.h`, `TrellisDesktop.h`, `TrellisOps.h` (screens
  `trellis_paint`, `trellis_ide`, `trellis_desktop`, `trellis_ops`), each
  with an e2e script exercising real drags and controls.

Proposed integration: promote `DockWorkspace.h` to
`afterhours/src/plugins/dock_workspace.h` (opt-in plugin, core untouched),
then wire the 150-item follow-ups in `docs/TRELLIS_LEARNINGS.md`
(allow-rules, snapshot rendering during motion, keymap/a11y, e2e dock
commands). Until then it stays local to `wm/src/` per owner direction —
test it here first. Update: WM PR #41 converts it to the canonical local
plugin at `src/plugins/dock_workspace/` (old screen-local path is a shim),
stacked on the tab-drag PR #40 and root-scaling PR #37.

## Faithful-remake feature requests — 2026-11-27

Filed from the 14-screen faithful-remake fidelity pass (WM PRs #42-#45,
#47) plus the layout/tab work (#37-#40). These are **feature flags for
afterhours**, not WM bugs: each row names the WM workaround that proved
the need, what already exists upstream, and the narrow ask. Button-by-button
real-game functions/destinations for the same screens are researched in
`docs/REMAKE_BUTTON_RESEARCH.md` (sourced; unverified rows are marked).

| # | Feature needed | WM evidence / workaround | Already upstream | Ask |
|---|---|---|---|---|
| F1 | **Word-art text**: gradient fill, stroke/outline, shadow/glow, skew on labels with correct measured bounds | FighterMenu angled "MainMenu"/selected name uses raw `HasUIModifiers().rotation` (PR #42); TransitionsLab `pro_text`/`get_pro` hand-roll a `gradient.fs` shader for glowing text | Rotation exists (`with_rotation` #282, subtree rotation + rotated images #474 — needs WM vendor bump); shimmer band #336 | Label-level fill/stroke/shadow + skew in `ComponentConfig`, both renderers, measurement/hitbox = transformed bounds |
| F2 | **UI subtree 2.5D transforms**: rotate + skew + perspective + **scale** inherited by children, custom draws, images, clipping and hit testing | Parcel phone is hand-drawn skewed quads; Kirby notebook uses `DrawTexturePro` because custom draw callbacks ignore div rotation (PR #45); Trellis panels were cut off when camera scale ≠ content scale (PR #37) | Subtree rotation inheritance #474 (upstream, pre-bump) | Scale/skew/perspective siblings of rotation inheritance; `on_draw_*` receives the composed ancestor transform |
| F3 | **Quad / chamfer / clip-path surfaces** for buttons and cards (background, border, clip in one config) | Fighter crystal card and Parcel phone are manual `draw_triangle_ccw`/`draw_quad` facets (PRs #42/#45); angled menu blades everywhere | Chamfered corners PR #306 open | Land #306, then quad/clip-path background+border so faceted cards are configs, not triangle soup |
| F4 | **Element shader effects**: attach a fragment shader + uniforms/progress to a UI element, masked to its rect/rounded corners | TransitionsLab goo/dissolve/shimmer/bend are custom `.fs` via `Effect::load`; Flight smoke is stacked gradient rects (PR #42) | Blur shader #309, uniform cache #383, shimmer #336; effect uniforms/matrix #314 open | Land #314 and add an element-level shader config (uniforms, progress track, corner/clip mask, none-backend no-op) |
| F5 | **Multi-stop gradient backgrounds** in `ComponentConfig` (angle + stops), not only separate fill components | Frozen `src/ui_workarounds/GradientBackground.h`; remake skies/smoke hand-stack `draw_rectangle_gradient_v` bands | imm gradient fill/line PR #256 open | Land #256 and/or add config-level background gradients usable by buttons/cards |
| F6 | **Drag-and-drop + tab-strip primitives**: press-threshold drag state, ghost chip, insertion caret, reorder, drag-out to split/float | Motion catalog G1 (five coordinated tracks in TransitionsLab `dragdrop`); DockWorkspace tab drag/reorder is ~300 lines of manual hit-testing (PR #40) | Drag-group list reorder #100/#346, pointer ownership #218, press arbitration #227 | A composite drag helper (follow/tilt/spring-home/settle) and a tab-strip drag model, ideally as part of the dock-workspace promotion above |
| F7 | **Layout QA geometry API**: named bounds, parent-overflow, interactive-pair overlap, partial off-screen — scroll-clip aware | `assert_within_parents` missed Trellis panel-body overflow (Paint/Ops, PR #37); WM grew `scripts/audit_screen_control_overlaps.py` + ad-hoc rect detectors | Layout-summary/intent is WM-local (`src/devtools/layout_audit/`); AH intent query still pending (see manifest gates) | E2E/layout query returning bounds + overflow/overlap findings so every consumer gets the same audit |
| F8 | **App-chrome safe areas** for example/gallery harnesses: reserved rects (launcher, HUD) screens can clamp against | 45 controls hid under WM's Browse launcher/HUD (PRs #38/#39); Trellis hand-clamps its toolbar (`toolbar_x_ending_before_launcher`) | WM gallery shell only | Optional examples-harness safe-inset API if the gallery shell is ever promoted; otherwise keep WM-local |
| F9 | **Vector icon/gauge primitives**: arc/ring-sector, semicircular gauge, small drawn-icon helpers | Angry Birds wifi fan + prohibition ring and Tycoon gauges are hand-drawn shapes (PR #47/#44) | `draw_poly`/polyline/chevron exist | Arc/sector/ring-progress + gauge primitives with the same styling knobs as other shapes |

Still AH-blocked from the pluginization list (unchanged): runtime
log-level/`log_once_per` parity for the WM log shim, and native
gradient-background + notification-badge primitives to replace the frozen
`src/ui_workarounds/` files (F5 covers the gradient half).

## Reference pass and new-widget labs, 2026-12-17

Filed while matching the 26 referenced screens to their mocks and building
labs for the rating, segmented-control, alert and gradient widgets plus the
runtime plugins. Each item is a library footgun a WM screen hit, not a WM
preference.

- **Rotated subtrees don't rotate everything.** The batched renderer shifts
  a custom draw's rect but doesn't turn the drawing, borders don't turn at
  all, and the slider maps raw mouse x against its unrotated rect.
  ParcelCorpsSettings draws its bezel as fills, turns custom draws about
  their own centre, and unturns the pointer before mapping; DeadSpace's
  plates rotate themselves to stay aligned with their text. F2 covers the
  transform ask, and this is fresh evidence for it.
- **Rating and segmented control hide keyboard focus.** Every star and
  segment is its own Tab stop, but the ring climbs to the whole widget, so
  nothing says which child has focus. Left and Right don't move focus,
  selection doesn't follow it, rating has no hover preview, read-only mode
  or star colour, and segmented_control doesn't clear `config.label`, so
  naming one that way paints text behind the segments.
- **Alert doesn't scale or wrap.** Its rows are unscaled leaves, so a titled
  alert is always 124px and a message-only one 74px, with a 28px icon and
  32px close target that don't scale either. The close target is a clickable
  div with no accessible name, the caller font never reaches the title or
  message, and long messages clip instead of wrapping.
- **Gradients ignore the box they fill.** Two stops and an axis bool only,
  and the fill ignores rounded corners and hover; each widget also gets one
  line, so a cross takes two. There's still no rounded-gradient or clip
  primitive, which Offsite, Guess Who and Secure Tunnel band around by hand.
- **Text effects stop short.** No blurred text shadow, horizontal squeeze,
  gradient fill or chromatic pair, so Flight's bloom is a translucent stroke,
  Islands uses letter spacing for the mock's 84%, and DeadSpace keeps one
  cyan shadow. Large display type also trips the overflow indicator unless
  its box is much taller than the CSS line box.
- **Plugin surfaces don't reach screens.** `CommandRegistry` only matters
  when a host registers it before the unknown-command handler, and screens
  never see the `SystemManager`, so a screen can't offer a real command; the
  lambda lab likewise owns a genuine `SystemBase` but must call `once(dt)`
  itself. `AssetPack` can't list its keys, look decisions have no
  serialization or unregister, and clearing the deterministic seed falls
  back to 1337 rather than to no seed.

## Mixer form stress test (Afterhours `4f72c1ca`)

### `form::slider` can exceed the row width; labels keep a fixed height

Run `nice -n 10 ./output/ui_tester.exe -w 854 -h 480 --layout-summary mixer_form_lab`.
To reproduce without the WM accommodation, use `inset = 20.f` and `min_height = 0.f`
in `src/systems/screens/MixerFormLab.h`. Each Level row measured 224 px wide.
The label took 33 px and the slider took 200 px, putting the right edge 9 px
outside the row. At 1920×1080 the row grew to 504 px and the slider was still
200 px. The Trim stepper stayed 128×36 and labels stayed 44 px tall even in
a 37 px row. `setting_row.h` assigns these sizes in pixels. The `form` helpers
accept a row `ComponentConfig` but don't expose `SettingRowConfig` slot sizes.

WM now gives the rows more space at 480p and reserves 44 px for labels.
`tests/e2e_scripts/383_mixer_form_lab.e2e` checks containment after resizing.
Let controls shrink to the space after the label or expose slot sizing through
`form`. Verify the original 224 px case without the WM accommodation, including
pointer hit bounds and the stepper arrows.

### `form::integer` enumerates the entire range and can overflow (source review)

`ui/form.h` builds a fresh string vector every frame, one element per integer.
The inclusive loop increments an `int` after emitting `max_value`, so even the
single-value range `[INT_MAX, INT_MAX]` overflows. `value - min_value` can also
overflow for a wide signed range. The mixer uses small bounds and cannot trip
this. Test the singleton endpoint under UBSan with a timeout. Step the numeric
value directly or reject unsupported spans before allocating. Check reversed
bounds, negative values and a limit narrowed while editing (covered by the mixer).
