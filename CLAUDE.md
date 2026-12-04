# scrawl

Hand-drawn doodles to the music for Resolume Arena/Avenue, as two FFGL plugins from one
core: `SW Scrawl` (`SK01`, source: the doodles over nothing, black or paper) and
`SW Scrawl Over` (`SK02`, effect: the same over the clip). Rings, bursts, bolts, curls and
a wobbly wave, set off by three onset detectors on Resolume's FFT (or by the beat), and
redrawn 24, 12 or 8 times a second by a hand model that boils every line. C++/GLSL, CMake
MODULE → two universal `.bundle`s (macOS) + Windows `.dll`s (CI, MSVC). MIT. Bundle ids
`com.stoatworks.ffgl.scrawl` and `com.stoatworks.ffgl.scrawl.over`.

Read `AGENTS.md` before touching the hand, the drawing clock, the bolt rule or the
harness's checks.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install to Resolume: `cmake --install build` (never from `~/Projects`)
- A frame of the source: `./build/sctest --out /tmp/scrawl.png` (100 frames, the beat
  driving because there is no audio)
- The effect on the harness's card with the synthetic band: `./build/sctest --over --audio demo --out /tmp/o.png`
- Real music: `--wav "/Applications/Resolume Arena/media/AV/Beat 001.wav"` (a stand-in
  for Resolume's FFT; see README Status). `--listen --wav PATH --frames 450` prints each
  band's onsets.
- List parameters: `./build/sctest --list` (`--over` for the effect's)
- Set anything by name: `--set "Palette=Neon" --set "Line Width=0.7"`; an option by index
  or name; `--set Hit=1` presses Hit
- Film: `./build/sctest --film 600 --size 1280x720 --audio demo | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - out.mp4`
- A clip through the effect: `ffmpeg -i in.mov -vf fps=60,format=rgba -f rawvideo - | ./build/sctest --over --pipe --size WxH --wav music.wav | ffmpeg …`
  Cue lines are `frame  Parameter Name  value` (`#` comments), interpolated linearly
  between a name's cues, so a press is three cues (0, 1, 0). An unknown name exits 2 before
  any frame; a partial frame at EOF ends with exit 0; a reader that hangs up ends with
  exit 1 (SIGPIPE ignored).
- Every program as compiled, and through this Mac's driver: `./build/sctest --shaders --out DIR`

## Verify
- Everything: `tools/verify.sh` (~40 s: reserved words, reversed smoothsteps, glslc, the
  demo's shaders and the crosscheck, the pin, a fresh universal build, both bundles through
  lipo/plist/codesign/oxbow probe + selftest, the programs through the driver, every check,
  the picture checks again on Apple's software renderer, "Repeats", `--offline`, the
  `--pipe` format, the negative controls, the mutants, the sweep, "Arena presets", the bench)
- **The ears**: `--onset`, `--bands`, `--music` (Resolume's own Beat loops), `--beat`.
- **The hand**: `--hand` (the boil's law, registration, pressure), `--boil` (the same out of
  the pixels), `--width`.
- **The drawing clock**: `--twos`, `--latency`.
- **The plugin**: `--defaults`, `--names`, `--determinism`, `--over-check`, `--resize`,
  `--state` (a host's own GL state, the read framebuffer apart and textures on units 0-7,
  through InitGL, 12 frames and DeInitGL).
- **The host's habits** (v0.1.1): `--diag` (the first constructors against 2 ms; the log
  folder made by mkdir(2) under a path with quotes and a `$`; must run first), `--follower`
  (an audio frame with no time moves nothing), `--clock` (Resolume's ms/s, three draws an
  instant in a burst and late in the frame: the unit by instant 4, 0 of 240 repeats move it),
  `--alpha` (the source straight, the Over premultiplied; also on the software renderer),
  `--repeats` (three draws an instant = one draw's frames, to the bit, plus a stopped clock).
- `--repeat N` (any check, `--film`, `--out`) draws every frame N times at one host time.
  verify.sh's "Repeats" step: bands, beat, determinism, twos, boil, width, latency,
  over-check, resize and alpha at `--repeat 3`, then a 240-frame `--film` of each plugin at
  one draw and at three, `cmp` byte for byte.
- **The checks can fail**: `--negative` (18 wrong models), `tools/mutate.sh` (12 mutants: 4
  GLSL, 8 C++; a mutated header deletes every object so its includers rebuild).
- What CI runs: `--offline` (the no-GL checks, `--diag` `--follower` `--clock` among them,
  and their negative controls; it says loudly that the pixel checks were not run) and
  `tools/glslc.sh`.
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`; skipped
  loudly without the backend checkout).
- No dead controls: `python3 tools/sweep.py` (27 parameters; `--no-context` shows what the
  context table holds up).
- Cost: `--bench` (720p/1080p/4K, a new drawing and a held one). v0.1.1, one run on a
  shared GPU: a new drawing 3.35 / 3.72 / 3.80 ms, a held one 0.26 / 0.37 / 0.86 ms.

## Arena presets
- SW Scrawl (`presets/arena/Sources/SW Scrawl/`) has six: Neon Night, Sketchbook, Speaker
  Stacks, Centre Shockwave, Plotter, Jittery Threes. SW Scrawl Over
  (`presets/arena/Video Effects/SW Scrawl Over/`) has five: Neon Scribble, Chalk Notes,
  Speaker Rings, Ink Margin, Glitch Centre. All Arena-only (there is no Preset control). One
  ledger, `SK01` (`arena_presets_embed(scrawl_core … SK01)`): both bundles carry all eleven.
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both: the
  build only embeds the XML. Ranges are slider positions; choices are by option NAME, looked
  up in `presets/arena-schema.json`.
- `keep`: Audio, Drive, Sensitivity, Bass Bins, Treble From, Seed; the Over also Backdrop,
  Mix and Opacity (Arena's own). Hit and the About block are never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a running
  Arena; redo it when a control changes. `check` and `shots` need Arena restarted on the new
  build. With no sound playing a preset shows only its quiet drawing (the beat, under Auto),
  and that's all `shots` can show.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the kit's
  `sync.sh`; edit the master. The constructor calls `installBundled`, which writes only
  inside Arena/Avenue, once per process, and never deletes: keep preset names stable once
  shipped. `STOATWORKS_ARENA_PRESETS=off` stops it.

## Notes
- **Lengths are frame heights**, the canvas 1 tall and `aspect` wide, origin in the middle,
  y up. Times are seconds of plugin clock (re-based from the host's time; jumps re-base).
- **The shaders decide nothing.** Every line is made by `hand::Draw` on the CPU; the GPU
  rasterises capsules with GL_MAX, blurs a quarter-size copy and composites.
- **A held drawing is the same picture to the bit**: the stroke and glow textures are made
  only when the drawing index changes (or a control, or the size), and re-composited.
- **Randomness is PCG**: a doodle's from `Hash( Seed, spawn count )`, a drawing's hand from
  `Hash( doodle, stroke, pass, drawing index )`.
- **Repeat draws** (v0.1.1): Resolume draws each instant 2+ times at one host time. At the top
  of `Advance()`, `IsRepeatDraw()`: a step under `kRepeatSeconds` (0.0005; raw units until
  the unit is known) and not back is a repeat, for up to `kMaxRepeats` (8) in a row. Nothing
  moves on a repeat. Keep the guard exactly as it is, and never set `lastHostTime` on a repeat
  (AGENTS.md trap 10).
- **No time, no movement**: a follower or onset detector at dt = 0 moves nothing; only the
  first frame since construction or `Reset()` snaps (`Audio.cpp` `coefficient()`, trap 11).
- **`StraightAlpha`** is set by the plugin alone: the source, acting only with no clip and
  Backdrop None. The demo sets it 0 (premultiplied canvas), so `sctest --out` at Backdrop
  None and the page agree only on opaque pixels (trap 12).
- **`ScopedGLState` (`GLState.h`)** wraps InitGL, ProcessOpenGL and DeInitGL and puts the
  host's bindings back, not zero: draw and read framebuffers apart, textures on units 0-7,
  the active unit, vertex array, array buffer, program, blend and its equation, and the rest.
- `smoothstep` with edge0 >= edge1 is undefined in GLSL; verify.sh greps for it.
- **`near`, `far`, `packed`, `noise1`-`noise4`** and the GLSL reserved words: verify.sh
  greps for all of them.
- **Arena addresses parameters by name**, lower case, spaces removed: names must be unique
  that way and no longer than 16 characters (`--names`).
- Option parameters arrive as the element's value (its index here); `OptionIndex()` clamps.
- Override `SetTextParameter` to return FF_SUCCESS for the About block, or no host can
  instantiate the plugin.
- `scrawl_core` is an OBJECT library: the registrations are file-scope constructors
  nothing references.
- Lives at `~/Projects/resolume/scrawl`. Public at github.com/stoatworks-labs/scrawl: a
  `v*` tag runs `release.yml`, and CI runs because the repo is public (the fleet's rule for
  Actions minutes).
- **Generated, do not edit:** `source/StoatworksAbout*.h` (stoatworks-backend's
  sync-about.py; the About block is the credit line and four buttons, so `PT_ABOUT_BUTTON_4`
  exists and Mix is id 32), and `ATTRIBUTIONS.md`, `.github/FUNDING.yml` and the issue forms
  once the backend's sync scripts have run on the public repo.
- The user guide is `docs/USER-GUIDE.md` (also on the website at
  stoatworks-labs.com/software/scrawl/guide/). A control change means a guide change.
- Parameter ids are **append only** from v0.1.0.

## Browser demo
- `demo/` is the page at https://scrawl-demo.stoatworks-labs.com (Cloudflare Worker
  `scrawl-demo`, a ROUTE on a proxied AAAA 100:: record -- the zone's custom domains are
  full; deleting the record takes the page dark with a green deploy). `deploy.yml` redeploys
  it on a push to main; by hand: `cf-run npx wrangler deploy`.
- `demo/shaders.js` is GENERATED: after changing `source/Shaders.cpp` run
  `python3 demo/tools/check_shaders.py --write`; verify.sh fails on drift, on a new piece
  the check does not list, and on a change to how `Programs()` joins them.
- `demo/plugin.js`'s PORT block (Maths, Controls, Hand, Doodles, Audio, Transport, the
  harness's demoSpectrum and Scrawl.cpp's clock/Listen/Advance/BuildDrawing) is held to the
  REAL plugin class by `demo/tools/crosscheck/crosscheck.sh` (verify.sh runs it; needs node
  and the submodule, no GL, ~30 s): change the C++ and the port with it. The printer splices
  demoSpectrum out of `tools/sctest/main.cpp`, so a change to the band is a change the port
  must follow. It builds the C++ `-ffp-contract=off`; the arm64 build is reported only. It
  links `demo/tools/crosscheck/arena_presets_stub.cpp` in place of the preset installer.
  Section H (v0.1.1) draws 160 frames three times each with a stopped clock, at Seed 11 (at
  Seed 0 one segment count flips by 1 against the native build). Now 2,360 frames, 318
  doodles, 2,266,717 segments, bit-identical.
- Pixels: `window.scrawlDemo.renderer` runs a fresh instance through N frames at n/60
  (`newInstance`, `SetAudio`, `SetTime`, `processFrame`), and the canvas read back compares
  with `sctest --frames N --size 960x540 --audio demo --out x.png`. Use headless Chrome with
  `--use-angle=metal`: SwiftShader's line edges come out up to ten levels apart.
- `demo/vendor/` is the shared kit: never edit it, re-vendor from
  `stoatworks-backend/resolume-demo/`.

## Not done yet
- In Resolume on macOS only driven through Arena 7.29's REST API (v0.1.1): both plugins
  load, all eleven presets listed, recalled exactly and drawn as stills with no sound
  playing. Never watched moving; no music has reached it in a host.
- Windows, v0.1.1: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded both plugins with every control as declared and listed and recalled all 11 presets exactly; the gate passed 15 checks and failed none (2 skipped). v0.1.0 was gated in Arena 7.27.1 on win-lab (llvmpipe,
  no sound): 15 passed, audio skipped; 2 + 2 controls live (Opacity too in one run), the rest
  inconclusive (the doodles never stand still), none dead, and a by-eye spot-check of Arena's
  frames saw the main ones work; plugin-bench `arena/expect/scrawl.json`.
- No OpenFX port, and no Preset control (the presets are Arena's menu only). No lettering
  ("KRAKOOM") and no aura round the clip's subject (AGENTS.md, the idea).

## Diagnostics

`source/Diag.{h,cpp}` is a log file only, with no crash handler (this runs inside
Resolume). It records the GL vendor/renderer, a shader that failed to compile, a
framebuffer that would not complete, the first time audio reached the FFT buffer, and the
preset installer's report when it had work to do. `SCRAWL_LOG_DIR` overrides the folder.
The folder is made by mkdir(2) a level at a time, never a shell (v0.1.1: `mkdir -p` through
`std::system` made nothing under a path with a quote). InitGL opens the log. Inside Resolume
the first constructor also runs the preset installer, which reads its ledger, may write
presets, and opens the log if it has anything to say: don't claim the constructor touches no
disk there.

    macOS    ~/Library/Logs/scrawl/scrawl.YYYY-MM-DD.log
    Windows  %LOCALAPPDATA%\scrawl\logs\scrawl.YYYY-MM-DD.log
