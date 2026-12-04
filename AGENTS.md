# AGENTS.md — scrawl

Why the code is the way it is. `CLAUDE.md` has the commands; this has the reasons, the
traps that cost time, and what is measured as opposed to assumed.

Public at github.com/stoatworks-labs/scrawl, released at **v0.1.0** on 2026-10-14.
**v0.1.1** adds Arena-native presets (eleven, below) and the fixes in traps 10-13:
the repeat guard, the follower at dt 0, straight alpha from the source, and the host's GL state
through InitGL and DeInitGL, plus mkdir(2) for the log folder. On macOS Resolume has only driven
it through its REST API (the presets); v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded both plugins with every control as declared and listed and recalled all 11 presets exactly; the gate passed 15 checks and failed none (2 skipped).

## The idea

Allan asked (2026-10-13) for "a new resolume plugin which creates scribbled lines to the
music, in the style of scott pilgrim vs the world". The film draws its sound into the air:
wavy rings off the amps, impact stars, zigzags, little curls, lines that boil because they
were drawn again for every drawing.

The one mechanism is **a hand that cannot hold still, drawing every doodle again for every
drawing.** The intended path belongs to the doodle and changes only with its age; the
error belongs to the drawing (`hand::Options::drawing`) and is all that changes between two
drawings of a still doodle. Everything the look needs falls out of that, and the harness
measures it (`--hand`, `--boil`, `--twos`). The music only decides what gets drawn and
when; it is three onset detectors (bassalt's, split into bands) and the transport.

The film's lettering ("KRAKOOM") and the aura round a character are not here: the first
needs a typeface and its own design, the second is about the clip's subject, not the air.
Both are the obvious v0.2 questions.

## Shape of the code

    source/Hand.*        the mechanism: a stroke's intended centreline -> capsules, with this
                         drawing's boil, registration and pressure
    source/Doodles.*     the vocabulary (Rings, Burst, Bolt, Curl, and the Wave) and the score:
                         spawn, expire, and Build( drawing time, exposure, index )
    source/Audio.*       three-band spectral-flux onsets, a level, the wave's six groups
    source/Transport.h   Resolume's BPM and bar phase -> the eighth notes crossed this frame
    source/Scrawl.*      the plugin: clock, the repeat guard, listening, the drawing clock, GL,
                         the composite
    source/Shaders.*     capsules (GL_MAX), reduce, blur, composite (StraightAlpha for the source)
    source/Controls.*    parameter ids and their conversions
    source/GLState.h     the host's GL state, saved and put back (ScopedGLState)
    source/ArenaPresets.* the fleet kit's preset installer, vendored (cmake/ArenaPresets.cmake)
    presets/arena.json   the eleven Arena presets, by hand; presets/arena/ the XML built from it;
                         presets/arena-schema.json the control list harvested from Arena
    tools/sctest         the harness; tools/{verify.sh,sweep.py,mutate.sh,glslc.sh}

The plugin's frame: `Advance()` (the repeat guard first: a repeat draw returns before
anything moves; then the clock, `Listen()` spawns at the frame's time, expire, the drawing
index), then only if the drawing changed (or a control did, or the size) `BuildDrawing()` +
`RenderDrawing()`, then the composite. `Advance` and `BuildDrawing` need no GL, which is how
the offline checks reach the real plugin class. InitGL, ProcessOpenGL and DeInitGL each run
under a `ScopedGLState`.

## Decisions

- **Source and effect, jackpot's shape.** A source can sit on its own layer over anything
  (Backdrop None is transparent); the effect draws over its clip. FFGL resolves one
  plugMain per binary, so they are two bundles from one OBJECT core. Ids `SK01`/`SK02`
  (free across `~/Projects` and `~/dev` on 2026-10-13).
- **The CPU draws, the GPU rasterises.** The hand is easier to state, check and keep
  deterministic in double precision on the CPU, and a drawing is at most ~50,000 capsules.
  The GPU draws each as an instanced quad and computes coverage from the distance to the
  tapered capsule.
- **GL_MAX blending.** Consecutive capsules overlap at every joint; "over" would darken
  every joint and every crossing. The union is what a pen leaves. Different colours
  crossing take the brighter per channel, which reads as light. The saved GL state had no
  blend equation, so it gained one (and the program).
- **The coverage ramp is one pixel wide, box-filtered:** clamp((r − d)/px + 0.5). Across a
  line of radius r ≥ ½ px the samples sum to exactly 2r, wherever the line lands, which is
  what `--width` checks.
- **Drawings are a clock, not a filter.** k = floor(clock × rate + 1e-6); the drawing is
  made at k / rate and shown until k + 1. Held frames re-composite the same textures, so a
  held drawing is the same picture to the bit, and costs a composite.
- **A drawing shows the middle of its exposure** (age = t_k − birth + exposure / 2). Made
  at t_k exactly, a doodle born on a boundary frame had age 0 and a write-on of nothing,
  so it missed its own drawing (see the traps).
- **Doodles spawn on the frame, not the drawing.** A hit's birth is the frame it arrived;
  the drawing quantises when it is seen, not when it happened, so a write-on's progress is
  right in the drawing that shows it.
- **Bolts ride the low band**, not a full-spectrum onset (see the traps), and are rate
  limited by Bolts: a gap of 0.4 + 1.6 × (1 − Bolts) s, a bar of 1 − 0.5 × Bolts on the
  low band's strength. That limit is the music drive's only: the beat drive spawns a bolt
  on every downbeat, and there Bolts sets only the size and the fork (and 0 is none).
- **Hit** spawns one of each kind at strength 1 through `Score::Spawn`, so a kind at 0
  stays out. It is one curl even at Curls ≥ 0.67, its bolt neither waits for nor resets the
  bolt gap (`lastBolt`), and it does nothing to the wave, which is never spawned.
- **A repeat draw is not a frame** (v0.1.1). Resolume draws each instant two or more times
  (output, preview, thumbnails) at one host time. The fleet's guard, exactly: a draw whose host
  time moved by less than `kRepeatSeconds` (0.0005 s; in raw host units, scaled once the unit
  is known) and not backwards is a repeat, for up to `kMaxRepeats` (8) in a row; the ninth
  counts, so a stopped clock still takes Hit. A repeat returns from `Advance()` before the clock,
  the unit vote, the analyser, the transport, Hit or the score, and shows the drawing already
  made; a control moved on a repeat remakes that drawing at the same index and time.
- **The source writes straight alpha** (v0.1.1). Resolume reads a source's pixels as straight
  colour and an effect's as premultiplied (the fleet's measurement in Arena 7.29). The
  composite's last step divides the colour out of the coverage only with `StraightAlpha` on,
  no clip and Backdrop None; Black and Paper are opaque and the Over is premultiplied, all
  byte for byte as in v0.1.0.
- **The host's GL state is put back, not zeroed**, in InitGL and DeInitGL as well as every
  frame (v0.1.1): the draw and read framebuffers apart, the 2-D texture on units 0-7, the
  active unit, the vertex array and array buffer among the rest (`GLState.h`).
- **The log folder is made by mkdir(2), a level at a time** (v0.1.1), never
  `std::system( "mkdir -p" )`, which forked a shell on the host's GL thread and made nothing
  under a path with a quote in it. InitGL opens the log; inside Resolume the first constructor
  also runs the preset installer, whose logger (`presetLog`) opens it first, so a constructor
  there does touch the disk.
- **Drive Auto** follows the music while any bin has been above 1e-5 within two seconds,
  and the beat otherwise, so the plugin does something on any machine, Arena gate included
  (win-lab has no sound device).
- **Placement** gives rings a different shape each way: `(( ))` arcs when scattered (full
  circles everywhere looked like bubbles), arcs facing the room from the Speakers, and
  full, overshooting circles round the Centre.
- **Wobble 0 is a plotter**, including the pressure's wander (0.15 × min(1, 2 × Wobble)):
  that is the control's meaning, and it gives `--width` a straight line to measure. The
  wander is at its full ±15% from Wobble 0.5 (the default) up, not only at 1. The landing
  and lift tapers don't depend on Wobble, so a plotter's strokes still taper at the ends.
- **Defaults** were chosen by looking at contact sheets over Resolume's own clips and
  loops: White with Glow 0.35, Line Width 0.0065, on twos, Scatter, Rings 0.7, Bursts 0.6,
  Bolts 0.4, Curls 0.5, Wave 0.5. The first look had rings growing to 70% of the frame;
  they were shrunk to about a third.
- **About block: generated, four buttons.** `StoatworksAbout.h` comes from
  stoatworks-backend's sync-about.py (2026-10-14), with the guide's URL, so the block is the
  credit line and User guide, Project page, Source on GitHub, Support the work. Until then it
  was a hand copy with three buttons; the guide's button added `PT_ABOUT_BUTTON_4`, which
  moved Mix from id 31 to 32 before v0.1.0 shipped. Ids are append only from v0.1.0.
  Scrawl.cpp's static_assert catches the day the block's size changes again.

## The traps, in the order they cost time

1. **A full-spectrum onset is the hi-hats.** The bolt rule was first "a full-band onset
   whose strength reaches its peak". The square root that lets a hat be heard at all makes
   33 bins of hat outweigh two bins of kick in both flux and level, so every bolt landed on
   a hat (`--bands`: bolts on 14 42 70 ..., the hat frames). Bolts now come from the low
   band.
2. **An onset's strength read from the envelope is shaved by its own attack.** At 60 fps a
   10 ms attack reaches 81% on the onset frame, so equal kicks read 0.84 of their peak and
   sat on the bolt's 0.8 bar. Strength is now the band's raw level against a peak of raw
   levels: an equal hit is 1.
3. **The host's first bar phase is not a leap.** The transport starts at 0 beats; the first
   `SetBeatInfo` with a phase of 0.3 moved it to 1.2 and "crossed" two eighths on frame 0
   (`--beat` with a host phase: one extra of everything). The first alignment is silent.
4. **A doodle born on a drawing's own frame was invisible in it.** Made at t_k, its age
   was 0, and a write-on at age 0 draws nothing, so a kick exactly on a boundary showed
   a drawing late. The exposure's midpoint fixed it; `--latency` covers every frame a kick
   can land on, and the mutant 0.5 → 0.0 is caught there.
5. **Angle bins lose data.** `--hand` first binned the displaced line's points into 720
   angle bins and took each bin's variance across drawings. 393 points into 720 bins left
   bins empty in some drawings, which wrecked the estimate (ratio 3.5-9.6). The hand
   resamples by arc length, so point i is the same point of the stroke in every drawing:
   the check follows each point instead.
6. **A clean test band hides a dead control.** The sweep found Sensitivity dead: every hit
   in the synthetic band is caught at every setting. `--audio ghost` adds a soft kick
   between the kicks, which only a sensitive detector hears. The test was wrong, not the
   control.
7. **Floor at the boundary.** A clock accumulated from frame deltas lands a hair under
   k / rate at a boundary, and floor() puts the frame in the previous drawing. The clock is
   re-based from the host's own time (exactly n / 60 in the harness) and the index nudged
   by 1e-6.
8. **GL_MAX leaks.** Leaving `glBlendEquation( GL_MAX )` set would make the next effect in
   the chain draw as a union. `--state` sets the host's equation to REVERSE_SUBTRACT and
   checks it comes back. From v0.1.1 `--state` sets up a host's own state (its vertex array,
   buffer, program, framebuffers with the read one apart from the draw one, textures on units
   0-7, an odd active unit) and checks it through InitGL, 12 frames and DeInitGL: v0.1.0's
   InitGL left the vertex array and array buffer at 0 (ffglex's scoped bindings), and every
   frame left the read framebuffer and units 0-3.
9. **The music drive must be told apart from the beat drive.** The synthetic band's kick is
   every 28 frames (128.6 bpm) on purpose: at 30 frames it would land on the transport's
   free-running 120 bpm beats and `--bands` could not tell which drove the rings.
10. **Every draw was a frame** (fixed in v0.1.1). Resolume draws each instant two or more
    times; up to v0.1.0 each one moved the pen, spawned and aged doodles and fed the analyser,
    and with the repeats late in a frame the unit vote's wall clock moved on every draw, so the
    unit was never decided and the plugin stayed on the wall clock (`--clock`: 8 of 240 repeats
    moved it with a burst, all 240 with late repeats; `--repeats`: 145 of 150 frames differed).
    **Keep the guard exactly as the fleet specifies it** (`kRepeatSeconds` 0.0005, `kMaxRepeats`
    8, `moved >= 0.0 && moved < kRepeatSeconds`), and **never move `lastHostTime` on a repeat**:
    it is set only after `IsRepeatDraw()` says no, so `moved` is measured from the last draw
    that counted, not the last draw, and a clock creeping in steps under 0.5 ms still adds up
    to a frame.
11. **A follower at dt = 0 snapped** (fixed in v0.1.1). `coefficient()` returned 1, a whole
    release, for a frame of no time, so a repeat collapsed every band's peak onto its level and
    its flux floor to nothing: silence drawn twice dropped the level to 0, a quieter frame drawn
    twice read 1.0 of its peak (0.7566 is right), and the ghost band drawn twice fired 63
    onsets where it has 48. **A follower or onset detector at dt = 0 must move nothing**; only
    the first frame since construction or `Reset()` snaps. The plugin skips repeats itself;
    the analyser keeps the rule for a stopped clock and any other caller (`--follower`).
12. **Straight alpha is the plugin's, and only the source's** (v0.1.1). `StraightAlpha` is set
    by the plugin alone: on for the source, and it acts only with no clip and Backdrop None.
    The browser demo sets it 0, because its canvas is premultiplied. So an `sctest --out` PNG
    at Backdrop None with partial alpha is straight colour while the page's pixels are
    premultiplied: the two agree only on opaque pixels, and a pixel comparison between them
    has to stick to Black, Paper or the Over. Up to v0.1.0 white edges came out off by 0.996
    and the glow dimmed the layer below (`--alpha`).
13. **The crosscheck's section H uses Seed 11.** At Seed 0 one segment count flips by 1
    between the port and the native (fused) build. That comparison is only reported, but Seed
    11 keeps every count the same on both builds, so the report stays like for like: don't
    put it back to 0.

## Would this hold on another rasteriser, at another raster?

- `--onset`, `--bands`, `--beat`, `--hand`, `--defaults`, `--names`, `--determinism`,
  `--music`: CPU, no rasteriser. `--hand`'s tolerance (20%) is four times the estimator's
  own error with 400 drawings, from the three sinusoids' spread (the variance of 1 − cos Δ
  is ½): measured 0.4-1.5%. `--music` thresholds on a binomial tail (p < 1e-4 against the
  2.5-frame window's chance rate of 0.356), not on a measured fraction; its worst band is
  5e-6. libm differences could move an onset by a frame, which the window absorbs.
- `--twos`: exact equality of whole frames on one context, 320×180 and 640×360. A
  boundary is integer arithmetic (n × rate / 60), not a float.
- `--boil`: 640×360 and 320×180; ratio 0.982 and 0.974 here, 0.98 and 0.97 on Apple's
  software renderer. The tolerance (27%) is three times the 120-drawing estimate's own
  error (about 9%). The centroid along a ray of a box-filtered line is unbiased to a few
  hundredths of a pixel against a spread of 0.85-1.7 px.
- `--width`: 640×360 and 320×180, three widths, worst 0.0023 px. The sum of a one-pixel
  box ramp is exact for r ≥ ½ px wherever the line lands (the narrowest is 1.08 px wide at
  320×180); the residual is the stroke buffer's half-float coverage (2⁻¹¹ of a few pixels),
  and the tolerance is 0.01 px.
- `--latency`: ink or no ink, at 320×180, at every frame offset within a drawing.
- `--over-check`: exact (0.0) at both rasters: with no stroke and no glow, the composite's
  arithmetic is x + 0 × y and mix( x, x, 1 ), and `mix( x, y, 0 )` at Mix 0.
- `--resize`, `--state`: raster-independent.
- `--diag`, `--follower`, `--clock` (v0.1.1): no GL, in `--offline`. `--diag` times the
  process's first constructors against a 2 ms bound (12-63 µs source, 5-7 µs Over) and must
  run first, before anything else constructs a plugin; outside Resolume the installer does
  nothing, so the harness's constructor makes no folder. `--clock` paces the unit vote's wall
  clock with `SetWallTimeForTest`, for draws in a burst and late in the frame, in ms and s.
- `--alpha` (v0.1.1): white over None to 5.96e-08, Neon over None read straight and laid over
  black against Neon over Black to 9.36e-08, and the Over on a transparent clip against the
  source premultiplied; passes again on the software renderer.
- `--repeats` (v0.1.1): exact equality of every float over 150 frames, both plugins,
  Resolume's clock (ms, voted, repeats late) and the harness's, plus a 30-draw stopped clock
  where Hit is taken within `kMaxRepeats + 1` draws. verify.sh's "Repeats" step runs bands,
  beat, determinism, twos, boil, width, latency, over-check, resize and alpha at `--repeat 3`,
  then `cmp`s a 240-frame `--film` of each plugin at one draw and at three.
- All of the GL checks pass again with `SCTEST_RENDERER=software` (verify.sh runs them).

## Mutation testing

`tools/mutate.sh` changes one character and requires the named check to fail. 12 of 12
caught (2026-11-29; the first eight since 2026-10-13), 4 in the GLSL and 8 in the C++:

| file | mutant | caught by |
| --- | --- | --- |
| Shaders.cpp | the coverage ramp's centre, + 0.5 → + 0.6 | `--width` |
| Shaders.cpp | the capsule's quad margin, + 1.5 px → − 1.5 px | `--width` |
| Shaders.cpp | Backdrop None's test, == 0 → == 1 (paper under the clip) | `--over-check` |
| Hand.cpp | the amplitude's 0.003 → 0.004 | `--hand` |
| Audio.cpp | the primed frame's flux 0 → 9 | `--onset` |
| Controls.cpp | On Twos 12 → 13 a second | `--twos` |
| Doodles.cpp | the exposure's midpoint 0.5 → 0.0 | `--latency` |
| Scrawl.cpp | beats in a bar 4 → 3 | `--beat` |
| Scrawl.cpp | the repeat guard's test, `moved < kRepeatSeconds` → `>` | `--repeats` |
| Audio.cpp | a frame of no time, `0` → `1` (a whole release) | `--follower` |
| Shaders.cpp | the source's straight alpha, `StraightAlpha == 1` → `== 0` | `--alpha` |
| GLState.h | the host's texture on unit 0 put back, `unit >= 0` → `>= 1` | `--state` |

A header has no object of its own, so for a mutant in a `.h` mutate.sh deletes every
`scrawl_core` object and whichever includes it is rebuilt (GLState.h is Scrawl.cpp's).

`--negative` runs 18 wrong models (unprimed analyser, rings expected on the snare,
onsets half a sixteenth late, 120 bpm assumed, the same hand twice, a hand 1.3× the law
twice, no taper, On Ones expected, two seeds expected to agree, a drawing every frame
twice, the same hand every drawing, the radius taken for the width; from v0.1.1 a frame of
no time applying a whole release, every draw counted as a frame under `--clock` and under
`--repeats`, and the source premultiplied as up to v0.1.0); all are detected. `--offline`
runs the ones whose check needs no GL.

## The sweep's context table

Hit acts only while its doodles live (20 frames); Bolts only after the first downbeat
(frame 120); Centre X/Y only under Placement Centre; the Colour only under Palette Colour;
Bass Bins and Treble From only with music on Drive Audio; Sensitivity only with a ghost
note in the music. `--no-context` makes those nine go dead.

## What is verified, and what is assumed

Verified on this Mac (Apple Silicon, 2026-10-13, and again for v0.1.1 on 2026-11-29):
everything in the README's Status table, `verify.sh` green (its oxbow host step and its
"Arena presets" step included), `oxbow probe` and `selftest` on both universal bundles.

**In Arena 7.29 on macOS (v0.1.1, 2026-11-29), through its REST API only:** both plugins
loaded; all eleven presets were listed and each recalled exactly (`arena_presets.py check`);
each was drawn there as a still on a test picture with no sound playing
(`arena_presets.py shots`, a contact sheet). Nothing more: nobody watched either plugin
moving in Arena's window, no music reached it, and the v0.1.1 fixes (traps 10-13) are proven
by the harness, not in Resolume.

Windows, v0.1.1: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded both plugins with every control as declared and listed and recalled all 11 presets exactly; the gate passed 15 checks and failed none (2 skipped).

Windows, v0.1.0 (2026-10-14): the MSVC x64 build was gated in Resolume Arena 7.27.1 on win-lab (Mesa
llvmpipe, no GPU, no sound device): 15 passed, 0 failed, 2 skipped (audio). Every control as
declared. Live, in both runs (the second, formal, on the
release build): Backdrop and Centre Y (source); Drive and Centre Y (Over), with Opacity
live in run 1 only.
Everything else inconclusive, none dead: the picture churns between any two grabs (noise
floor 7.5 levels on the source, 4.6 on Over), the gate's blind spot for a picture that never
stands still. The expectation is plugin-bench `arena/expect/scrawl.json`. A by-eye
spot-check after it (Arena's thumbnails, one control set at a time over REST): the palettes,
Backdrop Paper, Passes 3, Wobble 0, Line Width 1, Size 1, Placement Centre and the doodle
kinds at 0 all changed the source as described, and the Over drew on the gate's carrier and
gave it back untouched at Mix 0. Over a clip of tiny native size the Over's lines came out
very fat (Line Width is in that clip's frame heights); not looked into.

Assumed, and said so in the README:

- **Resolume's 64 FFT bins.** Never measured in the fleet. `--wav` and `--music` use a
  stand-in: a 2048-sample Hann window ending at the frame's time, mono, magnitudes folded
  into 64 equal bins to Nyquist, a full-scale sine's bin about 1. Bass Bins and Treble From
  exist to re-aim the bands if Resolume's spacing differs.
- **The AV loops are 128 bpm**, from their 7.5 s length.
- **Resolume's bar phase is a downbeat**, as across the fleet.
- **The clip is premultiplied** (Resolume's DXV clips with alpha are), and the composite is
  premultiplied "over" in the clip's own code values, as Resolume's own blending is.
- **Resolume reads a source's output as straight colour and an effect's as premultiplied**
  (the fleet's measurement in Arena 7.29, not re-measured here); the source's straight alpha
  rests on it.

Checked and left alone for v0.1.1: the segment buffer grows ×1.5 and the targets
reallocate only on a size change. A host that repeat-draws one instance at different sizes
(a thumbnail at its own size between output draws, say) would reallocate the targets on every
draw; not measured.

## The browser demo (2026-10-28)

`demo/` is <https://scrawl-demo.stoatworks-labs.com>, built to the fleet's `resolume-demo`
kit rules (`~/Projects/resolume/specs/DEMO-BRIEF.md`) in the 2026-10-28 demo sweep, in
slipstream's shape. What a reader of it must know:

- **The shaders are the plugin's**, all six pieces plus kVersion, spliced by
  `demo/tools/check_shaders.py --write` into `demo/shaders.js` and compared character for
  character. It also fails on a piece it does not list and on a change to the JOIN on either
  side (`Programs()`: every stage `Assemble( { kVersion, piece } )`, the three full-frame
  passes sharing the quad's vertex stage, and plugin.js's copy). All four programs compile
  and link in WebGL2 as spliced (ANGLE on Metal and on SwiftShader). GL_MAX, instancing,
  `gl_VertexID` and RGBA16F (with `EXT_color_buffer_float`) are all core-or-common WebGL2.
- **The CPU half is a port, held to the real plugin class.** `demo/plugin.js`'s PORT block is
  Maths.h, Controls.cpp, Hand.cpp, Doodles.cpp, Audio.cpp (rounded to float at every step, as
  the C++ keeps it), Transport.h, the harness's `demoSpectrum` and Scrawl.cpp's clock, Listen,
  Advance and BuildDrawing (`ScrawlFrames`). PCG32's 64-bit state is a BigInt; `Hash` is
  `Math.imul` and `>>> 0`. `demo/tools/crosscheck/printer.cpp` drives the REAL `ScrawlPlugin`
  without GL (as sctest's Bench does) and `run.mjs` the PORT block, sliced out of plugin.js,
  through `scenario.mjs`'s 2,360 frames: both plugins, the synthetic band, the ghost band and
  silence, Hit pressed in a frame, every Placement, Palette and Drawings, Passes 2 and 3, a
  control moved between drawings, a restart and a three-second stall, 50 fps as well as 60,
  and (v0.1.1) section H: 160 frames each drawn three times, Hit pressed and a control moved
  on a repeat, and a 20-frame stopped clock past `kMaxRepeats`, at Seed 11 (trap 13). The
  port carries the repeat guard and the dt-0 follower rule since v0.1.1. The printer links
  `demo/tools/crosscheck/arena_presets_stub.cpp` (an empty `installBundled`) in place of the
  preset installer, whose data CMake generates.
  **Against the C++ built `-ffp-contract=off` (the x86_64 slice's arithmetic, 2026-11-29):
  every event, onset, seed and segment count identical, all 9,712 analyser floats identical, 3
  of 4,268 doubles one ulp apart, and all 2,266,717 segments in 463 drawings identical to the
  bit (318 doodles).** No libm replay was needed: V8's Math and Apple's libm agreed on every
  value that reached a float. Against the native arm64 build (fused multiply-adds): the same
  events, onsets and counts; 108 of the analyser floats differ and 97.339% of segment
  coordinates are bit-identical, the rest within 1.2e-7 frame heights. Reported, not required.
- **The page sets `StraightAlpha` 0**, because its canvas is premultiplied; the plugin sets it
  for the source (trap 12). So at Backdrop None the page's pixels and `sctest --out`'s agree
  only where they are opaque.
- **The band is the harness's own text.** crosscheck.sh splices `demoSpectrum` out of
  `tools/sctest/main.cpp` into the printer (awk, from `constexpr int kDemoPeriod` to the
  function's closing brace), so the port is checked against what `sctest --audio demo` runs,
  not a third copy.
- **Mutants**: four deliberate changes to the PORT block (the hand's amplitude 0.003 to
  0.0031, the band's kick in bin 1, the snare's timing, a doodle's colour drawn from four
  rather than five) each fail the cross-check (2026-10-28).
- **The GL half only a reader checks** (the buffers, the instanced draw, GL_MAX, the glow's
  passes), so frames were compared with `sctest --frames N --size 960x540 --out` at the same
  settings: a fresh `ScrawlFrames` through N frames at n/60 via
  `window.scrawlDemo.renderer.processFrame`, the canvas read straight back. Seven cases of
  the source (defaults; Neon on Black; Ink on Paper with three passes; Centre at Wobble 0.9
  under the beat; Speakers on ones with the ghost band at Sensitivity 1; Colour with a Hit and
  Seed 7; Glow 0). **Chrome on Apple's GPU (`--use-angle=metal`): 99.996-100% of pixels
  identical, none more than one level of 255 apart.** SwiftShader: 92.8-98.8% identical, line
  edges up to ten levels apart, symmetric in sign: its rasteriser's arithmetic, since the
  segments are identical.
- **The music is a synthetic band, and the page says so** wherever it is chosen. A browser
  has no Resolume FFT parameter, and the fleet does not ask a visitor for a microphone. "Audio
  in" (a page control, not a plugin one) feeds the Audio buffer the harness's band, its ghost
  band, or silence; the band is sampled at the page's clock (frame floor(t x 60)), so at 60
  fps the plugin hears what the harness gives it. With silence, Auto falls back to the beat
  two seconds later, as the plugin does. There is no SetBeatInfo, so the beat drive is the
  Transport's own free-running 120 bpm.
- **Decided without asking**: both plugins on one page (`?plugin=over`, a new instance at the
  defaults); Passes, Seed (0-99 of 0-9999, conway's choice), Bass Bins and Treble From as
  dropdowns of their values, the slot stored (so `passes=2` in a link means 3 passes); Hit a
  toggle released after a frame, and a Hit button beside Audio in; `?audio=demo|ghost|none`,
  carried by Copy link; the Over's clips `scene` (default), `spot`, `grid`, `bars`, `ramp`,
  `detail`, `alpha`; the clock's seconds-or-milliseconds vote and its wall-clock fallback not
  ported (the page's unit is seconds; the harness skips it the same way); the harness's
  `--negative` hooks not ported.
- **Differences, all said on the page**: the synthetic band; no host transport; the CPU half
  a port (and how it is checked); the pixel comparison and SwiftShader's edges; the GL half;
  events and integers; a new instance on a Plugin switch; the page's clock; the Over's clips.
- **Verified headlessly** (Chrome over `--remote-debugging-pipe`, console and Log events
  collected): no console messages on Metal, under the page's own `_headers` CSP too (served
  by a local server that applies it); the source and the Over render; Palette, Backdrop and
  Passes change the picture; Wobble moved while paused redraws the held drawing and moving it
  back is bit-identical; Audio in to silence goes to the beat; Hit spawns four doodles and is
  released; Mix 0 gives the clip back; `?embed=1` renders the output alone; at 390 px wide
  nothing scrolls sideways. Under SwiftShader on a machine at load average ~97 the first frame
  took up to 14 s; on Metal, 1.6 s, then about 60 fps.
- **Live** needs the proxied AAAA 100:: DNS record for `scrawl-demo` (`wrangler.toml` has a
  ROUTE; the zone's custom domains are full), and `deploy.yml` the repo's
  `CLOUDFLARE_API_TOKEN` secret and `CLOUDFLARE_ACCOUNT_ID` variable. The live page logs one
  console error that is not the page's: the zone's injected challenge script, blocked by
  `script-src 'self'`, as on every `*-demo` host.

## Arena-native presets (v0.1.1)

Eleven presets in Resolume's own preset menu, written by the fleet kit
(`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`). SW Scrawl (Sources) has
six: Neon Night (Neon on Black, the default mix), Sketchbook (Ink on Paper, two
passes, no glow), Speaker Stacks (Neon on Black from the Speakers, Rings 1, Wave 0.8),
Centre Shockwave (Centre, on ones, the default pink Colour on Black, Size 0.75), Plotter
(Wobble 0, on ones, White over None) and Jittery Threes (on threes, Wobble 0.9, three passes,
Centre, White over None). SW Scrawl Over (Video Effects) has five: Neon Scribble
(Neon Night without a backdrop), Chalk Notes (White, two passes, Curls 0.7, Linger 0.7), Speaker
Rings (Speaker Stacks without a backdrop), Ink Margin (Ink, two passes, no glow: for light
clips) and Glitch Centre (Centre, on threes, Wobble 0.9, three passes, a mint Colour).

- **There is no Preset control, so every preset is Arena-only and `presets/arena.json` is
  written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake`
  (`arena_presets_embed(scrawl_core … SK01)`) compiles all eleven into the one OBJECT core,
  so each bundle carries both plugins' presets under one ledger keyed `SK01`, and whichever
  loads first writes them all. Commit both: the build needs nothing but CMake. verify.sh's "Arena presets"
  step runs the kit's `build . --check` and fails if the XML is stale; it is skipped loudly
  when the kit is missing (`ARENA_PRESETS_KIT` overrides the path).
- **Range values are slider positions**, as Arena stores them (Line Width 0.6 is 0.0071 frame
  heights, Size 0.75 is 1.41×; `Controls.cpp` has the curves), and choices are written by
  option NAME ("On Threes", "Speakers"), looked up in `presets/arena-schema.json`. A control a
  preset leaves out is written at its default (Centre X/Y, the Colour), not left as it was.
- **`keep` (no preset touches them):** Audio, Drive, Sensitivity, Bass Bins, Treble From and
  Seed in both; in the Over also Backdrop, Mix and Arena's own Opacity. Hit and the About block
  are buttons and never carried.
- **With no sound a preset shows only its quiet drawing**: Drive is kept, so under Auto it is
  the beat's doodles at Arena's tempo. The `shots` contact sheet was drawn with no sound
  playing, so it shows that, not the music's look. Ink Margin is near-black and all but
  vanishes on the shots' dark test picture: that's the preset, not a fault.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the control list
  into `presets/arena-schema.json` (redo it when a control changes); `check` and `shots` need
  Arena restarted on the new build, because it reads the preset folder once, at startup.
- **The install:** the constructor calls `installBundled` once per process, only inside Arena
  or Avenue. It replaces only a preset it wrote and the user hasn't edited, and never deletes
  one, so a renamed or dropped preset stays on users' disks: keep the names stable.
  `STOATWORKS_ARENA_PRESETS=off` stops it. `source/ArenaPresets.{h,cpp}` and
  `cmake/ArenaPresets.cmake` are vendored by the kit's `sync.sh`: fix the master, never here.
  The crosscheck links a stub instead (above).
- In Arena 7.29 on macOS all eleven were listed, recalled exactly and drawn as stills, never
  watched moving.

## Not done

- In Resolume on macOS, only driven through Arena 7.29's REST API (the presets listed,
  recalled and drawn as stills with no sound playing); never watched moving, never heard music.
- Windows, v0.1.1: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded both plugins with every control as declared and listed and recalled all 11 presets exactly; the gate passed 15 checks and failed none (2 skipped). v0.1.0 was gated in Arena 7.27.1 on win-lab, 15 passed
  with audio skipped, but only five controls separated from the churn (above), and no sound
  has reached it there.
- No OpenFX port, and no Preset control (the presets are Arena's menu only).
- No lettering, no aura round the clip's subject (see the idea).
