# scrawl

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. In Resolume on macOS it's only been
> driven through Arena's REST API: v0.1.1 loads both plugins in Arena 7.29, and their eleven
> presets are listed, recalled exactly and drawn there as stills on a test picture with no
> sound playing, never watched moving.
> On Windows v0.1.0's two plugins load, register and draw in Resolume Arena 7.27.1 on a machine
> with software rendering and no GPU or sound device, with every control as declared.
> v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded both plugins with every control as declared and listed and recalled all 11 presets exactly; the gate passed 15 checks and failed none (2 skipped).
> The numbers here are measured by an offline harness that drives the real
> plugin classes in a headless GL context: a held drawing is the same picture to the bit
> until the next one is due, the boil read back out of the rendered pixels matches the
> hand's stated law to 2-3%, a line's cross-section sums to Line Width to a few thousandths
> of a pixel, and a kick is on the page in the first drawing made after it. On Resolume's
> own drum loops (through a stand-in for its FFT, see [Status](#status)) every band's
> onsets fall on the loops' sixteenth notes far beyond chance. The checks are re-run
> against eighteen models that are wrong on purpose and have to fail, twelve one-character
> mutants of the shipped shaders and C++ have to be caught, and a control sweep fails if any
> parameter does nothing.

Hand-drawn doodles to the music, for Resolume Arena/Avenue, as two FFGL plugins: **SW
Scrawl**, a source, and **SW Scrawl Over**, the same over your clip. Rings of sound coming
off the speakers, impact stars on the snare, a zigzag bolt on the big kicks, little curls
floating up off the hi-hats, and one long wobbly line that is the music itself. They're
redrawn twelve times a second by a hand that can't hold still, so every line boils.

It's after the sound effects in Edgar Wright's *Scott Pilgrim vs. the World* (2010), where
a basement band's noise gets drawn into the air in felt tip. The plugin borrows the idea
and none of the film's artwork, and it has nothing to do with the film's makers.

![White hand-drawn doodles over a dark, gold-edged stage from Resolume's demo clips: a wobbly line across the middle, two jagged impact stars with spikes, a spiral, curls and wavy sound marks, some breaking into dashes](docs/hero.png)

<sub>SW Scrawl Over at its defaults on Resolume's own NeonRoom2 clip, with its Beat 001
loop driving it, 1.5 s in. Rendered by the plugin's offline harness (`sctest --over --pipe
--wav`), not captured from Resolume.</sub>

<!-- downloads:start -->

## Download

**[v0.1.0](https://github.com/stoatworks-labs/scrawl/releases/tag/v0.1.0)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`scrawl-0.1.0-macos-universal.dmg`](https://github.com/stoatworks-labs/scrawl/releases/download/v0.1.0/scrawl-0.1.0-macos-universal.dmg) | 477 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`scrawl-macos-universal.zip`](https://github.com/stoatworks-labs/scrawl/releases/latest/download/scrawl-macos-universal.zip) | 422 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`scrawl-0.1.0-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/scrawl/releases/download/v0.1.0/scrawl-0.1.0-windows-x86_64-setup.exe) | 236 KB |
| x64 · .zip archive | [`scrawl-windows-x86_64.zip`](https://github.com/stoatworks-labs/scrawl/releases/latest/download/scrawl-windows-x86_64.zip) | 256 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/scrawl/releases](https://github.com/stoatworks-labs/scrawl/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

**Every drawing is a new pass of a hand that can't hold still.** Effects animation is
drawn again for every drawing, twelve a second on twos, and no two passes of a pen land in
the same place. So each doodle has an intended path, a ring or a spike or a zigzag, and
each drawing of it gets its own error from the hand:

- **the boil**, a wobble along the line's normal: three sinusoids in arc length whose
  wavelengths belong to the doodle (a hand has a character) and whose phases belong to
  the drawing;
- **registration**, the whole pass landing a little off and a little twisted, as when a
  sheet isn't quite back on the pegs;
- **pressure**, the pen landing at the start of a stroke, lifting off the end, and pressing
  unevenly in between.

The error scales with the gesture, A = Wobble × (0.003 + 0.02 × extent) frame heights, so
a big circle wanders further than a small tick. Between drawings everything holds still,
the picture included. That's the whole look, and the rest falls out of it:

- **The line boils** at 24, 12 or 8 drawings a second, and nothing moves in between, which
  is what makes hand-drawn animation look hand-drawn.
- **Circles don't close.** A hand-drawn ring runs on past where it started, a little wide of
  it.
- **Strokes taper** where the pen lands and lifts, and a stroke being written on stops
  abruptly at the pen.
- **Wobble 0 is a plotter**: no boil, no registration error and no wander in the pen's
  pressure, so a still doodle comes out the same in every drawing. The ends still taper,
  since landing and lifting don't depend on Wobble.
- **Passes** draws everything two or three times with independent errors, for the sketchy
  doubled line.

The GPU decides nothing. The hand makes every line on the CPU as a chain of capsules; the
shaders rasterise their union, blur a quarter-size copy for the glow, and lay it over the
clip.

## The doodles

| doodle | what sets it off | what it does |
| --- | --- | --- |
| Rings | the kick (the low band) | 1-3 wavy lines spreading out from where the sound came from: arcs either side of it, `(( ))`, when scattered; arcs facing the room from the Speakers; full circles that never quite close from the Centre. They thin out and break into dashes as they go. |
| Bursts | the snare (the middle band) | spikes shooting out from an impact and shrinking to their tips; on a hard hit, a jagged star round it as well |
| Bolts | a kick as hard as the hardest lately (on the beat drive, the one) | a zigzag with a fork, written in one drawing, flickering on alternate drawings in its second half, then gone |
| Curls | the hi-hats (the high band) | a loop-the-loop or a spiral, written on, drifting off, and wiped from the tail |
| Wave | always, while there's sound | a line across the frame whose wiggle is the spectrum: six sines, the bass a slow swell and the top a fast fizz |

Doodles are born on the frame their hit arrives and appear in the next drawing, which on
twos is never more than a twelfth of a second later. A drawing shows each doodle as it is
half-way through its exposure, so a hit on a drawing's own frame is already on the page.

## What drives it

**Drive** picks what makes the doodles happen. *Audio* listens to Resolume's audio input,
the 64-bin spectrum it gives every FFGL plugin, and runs three onset detectors on it, one
per band, so a kick fires the rings and a hi-hat the curls even when the kick is ten times
louder. Each detector is bassalt's (spectral flux against its own running mean), primed on
its first frame so it isn't deaf for a second and a half after a clip is triggered. *Beat*
ignores the audio and follows Resolume's tempo: rings on every beat, a burst on two and
four, a bolt on the one and curls on the "and"s. *Auto*, the default, follows the music
when there is any and the beat when there isn't, so it does something the moment you drop
it on a layer.

**Hit** fires one of each doodle at full strength, for a pad on a controller: a set of
rings, a burst, a bolt and a curl. A kind turned down to 0 stays out, the bolt doesn't wait
for the last one, and it's one curl even when Curls would draw two a hat. The wave isn't
fired by anything; it's always there while there's sound.

## Controls

- **Draw:** Drive (*Auto*, *Audio*, *Beat*). Hit. Drawings (*On Ones*, *On Twos* or *On
  Threes*: 24, 12 or 8 new drawings a second). Wobble (how unsteady the hand is; 0 is a
  plotter). Line Width (0.0015 to 0.02 of the frame's height; the default 0.0065 is 7 px
  at 1080p). Passes (1 to 3). Size (0.5x to 2x every doodle). Linger (0.5x to 2x every
  lifetime). Seed.
- **Doodles:** Rings, Bursts, Bolts, Curls and Wave, how much of each; 0 is none. Rings
  sets 1-3 lines a set; Bursts sets 8-14 spikes, and the star appears from 0.5 on a hard
  hit; Bolts adds the fork from 0.5 and, while the music drives, lowers the bar for a bolt
  and the shortest gap between two, from nearly 2 s near the bottom to 0.4 s at the top
  (the beat drive puts one on the one of every bar, whatever Bolts is above 0); Curls draws
  two a hat from 0.67; Wave sets the line's height.
- **Place:** Placement (*Scatter* anywhere, round the *Centre*, or from two *Speakers*
  either side and low). Centre X and Centre Y.
- **Look:** Palette (*White*, *Ink*, *Neon* or the one *Colour*). Colour. Glow. Backdrop
  (*None*, *Black* or *Paper*; on the effect it goes under the clip, so it shows where the
  clip is transparent).
- **Audio:** Audio (Resolume's FFT buffer). Sensitivity (how quiet a note can be and still
  count). Bass Bins (how many of the lowest bins are the kick's band, 1 to 8). Treble From
  (where the hi-hats' band starts, 4 to 48).
- **About:** the credit line (name, version, licence, maker) and four buttons: User guide,
  Project page, Source on GitHub and Support the work.
- **Over** (the effect only, after About): Mix.

![Four frames: neon doodles on black; black ink doodles on cream paper; neon doodles from two speaker positions over a blue kaleidoscope clip; white doubled, sketchy doodles over red ERROR text](docs/set.png)

<sub>Palette Neon on Backdrop Black (the source); Ink on Paper with two passes; Placement
Speakers over Resolume's IntoTheGlow clip; three passes at Wobble 0.9 round the Centre over
its Cyberspace clip. Each with one of Resolume's AV loops driving it. Rendered by `sctest`.</sub>

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the panel) has six presets
for SW Scrawl and five for SW Scrawl Over. Scrawl has no Preset control, so all eleven are
Arena-only. Line widths below are at 1080p.

**SW Scrawl** (under Sources):

- **Neon Night**: Neon on Black, scattered, on twos: the default mix of doodles with a slightly
  heavier line (8 px) and a stronger glow (0.6).
- **Sketchbook**: black Ink on Paper in two passes, no glow, a thinner line (5 px) and a wobblier
  hand (0.6). Curls a notch up, the other doodles a notch down, and they linger a little longer.
- **Speaker Stacks**: Neon on Black from the two Speakers: Rings at full (three lines a set) and a
  tall wave (0.8), bursts, bolts and curls turned down, a steadier hand (0.4).
- **Centre Shockwave**: everything from the middle, on ones, in the pink Colour on Black with a
  strong glow (0.7). Rings and bursts near full and bolts up, doodles 1.4× the size and shorter
  lived, a heavy line (10 px).
- **Plotter**: Wobble 0 on ones, White over nothing (Backdrop None), a thin line (4 px) and a
  faint glow: the default mix, drawn by a machine.
- **Jittery Threes**: on threes, Wobble 0.9 and three passes, round the Centre, White over
  nothing: the default mix (bolts a little up) as a nervous, sketchy hand.

**SW Scrawl Over** (under Video Effects):

- **Neon Scribble**: Neon over the clip, scattered, on twos: Neon Night without the black.
- **Chalk Notes**: White in two passes, a faint glow (0.1), a wobbly hand (0.7) and a thinner line
  (5 px). Mostly curls (two a hi-hat), with the rest turned down; smaller doodles that linger
  longer.
- **Speaker Rings**: Speaker Stacks over the clip: Neon from the Speakers, Rings at full and a tall
  wave.
- **Ink Margin**: near-black Ink in two passes, no glow, a wobblier hand. It's for light clips: on a
  dark one the ink hardly shows.
- **Glitch Centre**: round the Centre, on threes, Wobble 0.9 and three passes, in a mint green:
  bursts and bolts to the fore, curls down.

`presets/arena.json` has the exact names and values; the
[user guide](docs/USER-GUIDE.md) says what each control does. **Scrawl draws to the music, so with
no sound playing a preset only shows its quiet drawing**: on Drive Auto that's the beat's doodles
at Resolume's tempo, on Drive Audio nothing at all. The stills Arena drew of each were made with no
sound playing.

There's nothing to install: the first time Arena or Avenue loads Scrawl, it writes them into
`Documents/Resolume Arena/Presets/Sources/SW Scrawl/` and
`Documents/Resolume Arena/Presets/Video Effects/SW Scrawl Over/` (Avenue's own folders in Avenue)
before Resolume reads those folders. Loaded anywhere but Resolume, it writes nothing. No preset
touches the audio (the Audio routing, Drive, Sensitivity, Bass Bins and Treble From) or Seed; the
Over's also leave Backdrop, Mix and Arena's own Opacity alone. Scrawl only replaces a preset it
wrote and you haven't changed: edit one and yours stays, delete one and it stays gone. Delete the
`SW Scrawl` or `SW Scrawl Over` folder to get them all back, or set
`STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

## Status

**v0.1.1, and early days.** v0.1.0 came out on 2026-10-14. v0.1.1 adds the presets above, and:

- **The output, the preview and the thumbnails show the same picture.** Resolume draws the same
  frame more than once, for each of them, and every extra draw used to move the pen, spawn or age
  doodles and move time on. Now a repeated draw changes nothing.
- **The audio doesn't fire twice, or drop to nothing, when Resolume draws a frame twice.** A
  second draw of the same moment used to count as a whole release: a gap drawn twice dropped the
  level straight to nothing, a quieter note read as full strength, and onsets fired that
  shouldn't have (63 where a test band has 48).
- **Scrawl locks onto Resolume's clock** even when Resolume draws several times a frame. Before,
  it could stay on its own clock and move the pen on with every draw.
- **The source over Backdrop None looks right on top of another layer.** Line edges and the glow
  are the ink's own colour, not a dark fringe, and the glow no longer dims the layer below. Black
  and Paper, and the Over effect, are unchanged.
- **Both plugins hand back all of Resolume's graphics state**, when they load and unload as well as
  every frame.
- **Loading runs no shell command**, and the log folder is made properly under a path with a quote
  in it (an apostrophe in your home folder's name used to mean no log at all).

User guide:
[stoatworks-labs.com/software/scrawl/guide](https://stoatworks-labs.com/software/scrawl/guide/)
(the same text is [docs/USER-GUIDE.md](docs/USER-GUIDE.md)). Project page:
[stoatworks-labs.com/software/scrawl](https://stoatworks-labs.com/software/scrawl/).

**macOS, v0.1.1 in Resolume Arena 7.29**: Resolume has only driven it through its REST API.
Both plugins load, and every one of the eleven presets is listed under SW Scrawl or SW Scrawl
Over and recalls exactly the values `presets/arena.json` asks for, read back through the API.
Each was drawn there as a still on a test picture with no sound playing; none was watched moving,
so the boil, the music and the fixes above are proven by the harness, not in Resolume. On this
Mac, `oxbow probe` also reads both bundles the way a host does and finds `SW Scrawl` / `SK01` /
source and `SW Scrawl Over` / `SK02` / effect, and `oxbow selftest` renders through them.

On Windows, v0.1.0's x64 build loads, registers and draws in Resolume Arena 7.27.1 on the fleet's
Windows machine, which has software rendering (Mesa llvmpipe), no GPU and no sound device,
so the beat drives it there. It passed all 15 of the fleet's Arena checks that can run there
(the audio ones are skipped): every control as declared, by name, order, type, range and
default, and nothing in Arena's log. That gate is a blunt instrument for this plugin,
though. It decides whether a control does anything by comparing frames grabbed a moment
apart, and Scrawl redraws and adds doodles all the time, so only Backdrop and Centre Y on
the source, and Drive and Centre Y on the effect (Arena's own Opacity too, in one of two
runs), stood clear of the churn. The rest came back too close to call, and none came back
dead. So I looked instead. With the controls set one at a time through Arena's own API, the
frames it served showed Paper and Ink, Neon, a colour of my own, three passes, a smoother
line at Wobble 0, a fatter one at Line Width 1, bigger doodles at Size 1, the rings gathered
at Placement Centre and the wave alone with the other doodles at 0; and the effect drawing
over the clip at its defaults and in Neon, with the clip untouched at Mix 0.
v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded both plugins with every control as declared and listed and recalled all 11 presets exactly; the gate passed 15 checks and failed none (2 skipped).

The About block is the generated one, with the guide's button. There's no OpenFX port, and
no Preset control: the presets are only in Resolume's own menu. There is a
[browser demo](#browser-demo), which is not the plugin.

What's measured, on this Mac:

| | |
| --- | --- |
| on twos | over 4 s, the picture changes on **exactly** the frames a new drawing starts on: 96 at On Ones, 48 at On Twos, 32 at On Threes, at 640x360 and 320x180, source and Over, and on no others |
| the boil, from the hand | 400 drawings of a circle at two sizes and two Wobbles: the radial spread between drawings is the law's A²(1/2 + 1/16) to **0.4-1.5%** |
| the boil, from the pixels | one ring held still and drawn 120 times on ones: its radius read back along 282 rays spreads by the law to **2-3%**, at 640x360 and 320x180 |
| the pen | a stroke's ends at zero width and its middle at exactly half Line Width; stopped half-way, it's still pressing; at full Wobble the pressure wanders within ±15% (the wander reaches its full ±15% at Wobble 0.5 and stays there) |
| line width | a flat line's every column of coverage sums to Line Width in pixels to **0.0023 px** (half-float coverage), three widths, two rasters |
| latency | a lone kick is on the page in the first drawing made at or after its frame, at 24, 12 and 8 drawings a second, for every frame it can land on |
| the bands | from a cold start mid-song, the kick fires only the low band, the snare only the middle and the hats only the top, each on its own frame; rings, bursts and curls are born on exactly those frames |
| real drums | Resolume's six Beat loops (128 bpm) through the stand-in FFT: each band's onsets are **80-100%** on the sixteenth notes, against 36% by chance (p ≤ 5e-6 for every one of 18) |
| the beat | with no audio, at 100 bpm free-running and at 128 bpm from a host bar phase: every doodle born within a frame of its eighth note |
| silence | Drive Audio draws nothing; Auto falls back to the beat |
| the composite | with nothing drawn, or at Mix 0, the clip comes through **bit-identical**, alpha and all |
| straight alpha | from v0.1.1: the source over Backdrop None writes straight colour, as Resolume reads a source: white ink's soft edges and glow are white to **6e-8** (v0.1.0: off by 0.996), and Neon over None laid over black is Neon over Black to 9e-8; the Over is unchanged |
| GL state | from v0.1.1 through InitGL, 12 frames and DeInitGL: a host's own state (viewport, vertex array, array buffer, program, active unit, draw and read framebuffers, pack buffer and alignments, blend and its equation, scissor, clear colour, the textures on units 0-7) comes back as it went in, source and Over (v0.1.0: loading left the vertex array and array buffer changed, and every frame the read framebuffer and units 0-3) |
| repeats | from v0.1.1: each instant drawn three times, as Resolume draws for its output, preview and thumbnails, gives one draw's frames: **0** of 150 frames differ, source and Over, with music and a Hit, on Resolume's clock and the harness's (v0.1.0: 145 of 150); ten of the checks above pass again with every frame drawn three times; a 240-frame film of each plugin with music is the same bytes at one draw an instant and at three |
| Resolume's clock | from v0.1.1: milliseconds or seconds, three draws an instant, early or late in the frame: the unit decided by the fourth instant and the clock moved on **0** of 240 repeats (v0.1.0: 8 of 240, and with the repeats late, all 240) |
| audio drawn twice | from v0.1.1: an audio frame with no time passed moves nothing; ten seconds of the ghost band with every frame given twice fires on the same **48** frames as given once (v0.1.0: 63) |
| loading | from v0.1.1: first constructors 12-63 µs (source) and 5-7 µs (Over); the log folder made without a shell, under a path with a quote, double quotes and a `$` in it (v0.1.0: no folder, no log) |
| Arena presets | from v0.1.1: the preset XML compiled into both plugins is what `presets/arena.json` says (the preset kit's `build . --check`) |
| second rasteriser | every picture check above, straight alpha included, passes again on Apple's software renderer |
| negative controls | **18** deliberately wrong models, **all 18** detected |
| mutants | **12** one-character mutants (4 in the GLSL, 8 in the C++), **all 12** caught |
| dead controls | **27** parameters swept, all live: every one but the Audio buffer and the About block (Hit included, and the colour's red, green and blue counted apart) |
| Resolume Arena 7.29, macOS, through its REST API | v0.1.1: both plugins load; all 11 presets listed, recalled exactly and drawn as stills on a test picture, with no sound playing |

Render cost (`sctest --bench`, v0.1.1, busy: every kind at full, a Hit every ten frames,
Passes 3, up to 50,000 capsules a drawing, the median of 120 frames, one run on a machine whose
GPU was shared with other jobs): a new drawing **3.35 ms at 720p, 3.72 at 1080p and 3.80 at
4K**; a held one 0.26, 0.37 and 0.86 ms. On twos a new drawing is one frame in five.

What **isn't** verified yet:

- **Resolume has only driven it through its REST API.** Arena 7.29 on macOS loads both
  plugins and recalls their presets, but nobody has watched them in Arena's own window, heard
  music through them in a host, or put them in a show. v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded both plugins with every control as declared and listed and recalled all 11 presets exactly; the gate passed 15 checks and failed none (2 skipped).
- **Resolume's FFT is a guess.** Nobody in the fleet has measured what's in its 64 bins
  (magnitude or power, window, frequency spacing). The real-drum check feeds the loops
  through a stand-in: a 2048-sample Hann window, magnitudes folded into 64 equal bins up to
  Nyquist. If Resolume's bins are spaced differently, Bass Bins and Treble From are how you
  put the bands back on the kick and the hats.
- **The 128 bpm of the loops is inferred**, from their length (7.5 s is four bars at 128).
- **The bass and synth loops are off the grid.** A bass slide never stops rising, so it
  fires the low band all over the place. Fair enough, but it means Rings on a bassline is
  busier than on drums.
- **Resolume's bar phase** is trusted as a downbeat, as across the fleet, unmeasured.
- **The film's lettering isn't here.** No "KRAKOOM" or "RIIING": that needs a typeface and
  its own design, and it's the obvious v0.2.
- **No outline of the subject.** The film draws a crackling aura round its characters; this
  draws in the air, not round anything in the clip.

## Browser demo

**<https://scrawl-demo.stoatworks-labs.com/>**: both plugins, every control with its own
name, group and default. The capsule, reduce, blur and composite passes are the plugin's own
GLSL, spliced unedited into `demo/shaders.js` (`demo/tools/check_shaders.py`, run by
`tools/verify.sh`, fails on a changed character). The CPU half (the onset detectors, the
transport, the score, the hand and the drawing clock) is a JavaScript port, and
`demo/tools/crosscheck/` holds it to the **real plugin class** driven without GL: over 2,360
frames of both plugins, every frame drawn three times among them, the same 318 doodles are
spawned on the same frames from the same seeds, and all 2,266,717 capsules come out identical to
the bit (against the plugin built without fused multiply-adds; within about 1e-7 frame heights
of the arm64 build).

There's no Resolume in a browser, so there's no music either. The page feeds the Audio input
the harness's synthetic band (`sctest --audio demo`: a kick every 28 frames, snare, hats), not
your music and not an FFT of anything, and says so; it can also be the ghost band or silence,
under which Auto follows the plugin's own free-running 120 bpm, there being no host transport.
It needs WebGL2 with `EXT_color_buffer_float`. Passes, Seed (0 to 99 of 9999), Bass Bins and
Treble From are dropdowns, and Hit a toggle the page releases. It is a demo, not the plugin,
and the page says what it does not reproduce.

## Build

It's C++17 + GLSL 4.10, CMake and FFGL 2.1 (the SDK is vendored as a submodule). macOS
builds are universal (arm64 + x86_64); Windows needs GLEW via vcpkg.

    git clone --recursive https://github.com/stoatworks-labs/scrawl
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    cmake --install build          # into Resolume's Extra Effects

## Building and testing

The offline harness renders the real plugin classes headlessly:

    ./build/sctest --out /tmp/frame.png                 the source, 100 frames in
    ./build/sctest --over --audio demo --out /tmp/o.png the effect, with a synthetic band
    ./build/sctest --wav "Beat 001.wav" ...             a real WAV through the stand-in FFT
    ./build/sctest --listen --wav "Beat 001.wav"        what the three bands hear
    ./build/sctest --onset            each band fires on its own instrument, from a cold start
    ./build/sctest --bands            rings, bursts and curls born on their hits
    ./build/sctest --music            Resolume's drum loops: onsets on the sixteenths
    ./build/sctest --beat             the beat drive, to the frame
    ./build/sctest --hand             the hand's boil, registration and pressure
    ./build/sctest --twos             new drawings on the boundaries, held between
    ./build/sctest --boil             the boil, out of the pixels
    ./build/sctest --width            a line's cross-section is Line Width
    ./build/sctest --latency          a kick lands in the next drawing
    ./build/sctest --over-check       the clip untouched with nothing drawn, and at Mix 0
    ./build/sctest --resize           a size change mid-show
    ./build/sctest --state            a host's own GL state comes back, through InitGL, frames and DeInitGL
    ./build/sctest --alpha            the source writes straight colour, the Over premultiplied
    ./build/sctest --diag             a quick first constructor; the log folder made without a shell
    ./build/sctest --follower         an audio frame with no time passed moves nothing
    ./build/sctest --clock            Resolume's clock: the unit decided, a repeat moves nothing
    ./build/sctest --repeats          three draws an instant are one draw's frames, to the bit
    ./build/sctest --repeat 3 --twos  any check or film with every frame drawn three times
    ./build/sctest --negative         every check above, against a wrong model
    ./build/sctest --offline          the checks that need no GL (what CI runs)
    tools/mutate.sh                   one character of the shaders and C++, changed
    ./build/sctest --bench            720p through 4K
    python3 tools/sweep.py            no control is silently dead
    tools/verify.sh                   all of it, in under a minute

Filming uses the fleet's frame format and cue sheets:

    ffmpeg -i clip.mov -vf fps=60,format=rgba -f rawvideo - \
      | ./build/sctest --over --pipe --size 1280x720 --wav music.wav \
      | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - out.mp4

`tools/verify.sh` also runs the new checks, a "Repeats" step (ten checks with every frame
drawn three times, then a 240-frame film of each plugin at one draw an instant and at three,
byte for byte) and an "Arena presets" step. The presets in Resolume's menu are written by hand
in `presets/arena.json`. `arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under `presets/arena/`, which
is committed and compiled into both plugins, and that step checks it is current.

This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT.

The hand's model is mine: sinusoids in arc length for the boil, a disc for the
registration, minimum-jerk (Flash and Hogan, 1985) for the pen's write-on. The onset
detector is spectral flux with an adaptive threshold, from the literature by way of the
fleet's own macroblock and bassalt. Nothing is copied from the film.
