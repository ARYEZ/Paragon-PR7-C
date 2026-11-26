# Handoff: PR7-C's channel strip into PR7-S's MixConsole

For a Claude session working in **ARYEZ/Paragon-PR7-S** (the family's DAW). Written from a PR7-C session on
2026-11-26, against **PR7-C 0.4.7** (commit `9ac30e6`, repo `ARYEZ/Paragon-PR7-C`) and **PR7-S 0.239.0**
(commit `9b2f7cb`). Read PR7-S's own CLAUDE.md first; it wins wherever this brief and it disagree. Check both repos
for anything newer than those commits before you start.

## The goal (the owner's idea)

Give every PR7-S mixer channel a built-in **Channel Strip** section, the way Cubase's MixConsole has one beside the
inserts, made of what PR7-C (the family's console channel-strip plugin) still does that nothing else in the family
does. PR7-C's limiter already moved to PR7-X (GUILLOTINE), and PR7-S's channels already have their own EQ, so
what's left to bring over is:

| Module | What it is in PR7-C | Notes for PR7-S |
|---|---|---|
| **Console colour** | THD (2nd + 3rd, grows with level like a line amp), V GAIN (hiss + 50 Hz hum), the 72 console channels (small per-channel tolerances), ANALOG / DIGITAL stereo mode, RANDOM CH. ONE / ALL | The family's only console character. Inside a DAW, RANDOM CH. can see every channel in the song (PR7-C's registry only sees instances in the same process). |
| **Gate / expander** | Gate with 3 dB hysteresis or EXP with ratio; RANGE; −30 range shift; FAST / MED / SLOW attack; HOLD; RELEASE exponential or LINEAR; LINK | |
| **Compressor** | VCA / OPTO / FET / **MODERN** (with its CLEAN / 2ND / 2+3 distortion lever), SOFT ratio to ∞, ATTACK, RELEASE, AUTO, MAKE UP, LINK | PR7-X's CONSTRICTOR has VCA / OPTO / FET only: MODERN exists only in PR7-C. |
| **SC FILTER** | HPF / LPF / HIGH Q on the shared detector (gate **and** compressor), **EDGE** (+8 dB bell at 6 kHz in the detector), LISTEN | Shapes only what the dynamics hear, never the audio. |
| **Saturation** | DRIVE (level-compensated), HARMONICS (2nd ↔ 3rd), VCA CLIP, MIX; 4× oversampled | |
| **Stereo tools** | MONO MAKER (Linkwitz-Riley, mid/side phase kept), STEREO WIDTH (sides only) | Same code PR7-X's BINARY uses. |

Not needed: PR7-C's 5-band EQ and HPF / LPF (PR7-S's channel EQ covers them: pre gain, phase invert, low / high
cuts 6-96 dB/oct, four bands), its limiter (PR7-X), its INPUT / Ø / MUTE / fader (PR7-S's channel has them), its
presets as such (see "Decisions" below).

## The catch to solve first: delay compensation

**PR7-S's engine has no plug-in delay compensation** (as of `9b2f7cb`: no `getLatencySamples` or compensation
anywhere in `source/engine`). Any insert that delays the sound already plays late in PR7-S: PR7-C's constant
7 samples, PR7-X's look-ahead, true peak and oversampling.

PR7-C's saturation (4× IIR oversampling, 4.43 samples) and THD (2× IIR, 3.14 samples) delay the sound. PR7-C 0.4.4
fixed exactly this problem in its own world: it reports a **constant** 7 samples to the host and, while those
modules are off, delays the audio by their rounded share (`FixedDelay`), so the delay never changes and the host
lines the tracks up. Without compensation in the mixer, a built-in strip would bring back the smear 0.4.4 fixed:
the same sound on two tracks (a snare's top and bottom mics) with SATURATION on one comb-filters, first notch near
5.4 kHz.

So, in this order:
1. **Delay compensation in PR7-S's mixer** (worth doing on its own: it fixes every latent insert too). Each path to
   the master (tracks, groups, FX returns, sends) delayed so everything arrives together; recompute when a plug-in
   reports a new latency. Cubase's manual calls this "Delay Compensation". Ask the owner how they want it shown.
2. **Then the Channel Strip**, with each channel reporting its constant strip latency (SAT 4 + THD 3) to that
   compensation, whatever is switched on (PR7-C's reasoning: a delay that comes and goes glitches and smears).

The alternative, running SAT and THD without oversampling so they add no delay, brings back aliasing (PR7-C measured
a 9 kHz tone's folded harmonics at −40 dB before oversampling). Ask the owner before choosing it.

## What to copy from PR7-C

All in `source/dsp/` of PR7-C at `9ac30e6`, plain C++ on JUCE (`juce_dsp`), namespace `effects`, no UI, real-time
safe (no allocation or locks in `process`). The headers' comments explain each design; PR7-C's CLAUDE.md
("The modules") has every number and the reasons behind them.

| File | Lines | Needs |
|---|---|---|
| `ConsoleColour.h/.cpp` | 72 / 191 | EffectUtils |
| `ConsoleChannel.h` | 65 | (the 72 channels' tolerances, hashed from the number: always the same) |
| `Gate.h/.cpp` | 61 / 136 | EffectUtils |
| `Compressor.h/.cpp` | 109 / 260 | EffectUtils (FET / MODERN grit at 2×) |
| `Saturation.h/.cpp` | 78 / 160 | EffectUtils |
| `StereoTools.h/.cpp` | 53 / 111 | EffectUtils, Biquad |
| `ChannelEq.h/.cpp` | 95 / 201 | Biquad: only for `EqBand` (EDGE) and `CutFilters` (SC FILTER's HPF / LPF) |
| `Biquad.h` | 104 | cookbook filters |
| `EffectUtils.h` | 272 | `BypassFade` (20 ms on / off fades), `FixedDelay`, `RecentInput` (primes the oversampling filters at switch-on instead of running them while off: idle cost 8× lower) |
| `source/ChannelRegistry.h/.cpp` | 41 / 75 | RANDOM CH.; in PR7-S, replace with a lookup over the song's channels |

PR7-S has its own `Eq.h` / `Biquad`: keep PR7-C's under its own names or namespace so they don't clash.

The glue is in PR7-C's `source/PluginProcessor.cpp`, `processModules` (read it whole):
- the module order (PR7-C's is fixed: HPF/LPF → GATE → COMP → EQ → LIMIT → SATURATION → colour → stereo tools);
- the **shared detector**: the audio at the gate's input, through the SC FILTER (and EDGE), feeding both the gate
  and the compressor; LISTEN crossfades the output to it (delayed by the strip latency, `listenDelay`);
- `updateSides()`: each side (L / R) is its own console channel: ANALOG = chosen channel and the next, DIGITAL = the
  chosen one twice; colour off = both channel 1 (the exact design, bit-exact);
- the processor runs modules in stretches no longer than the prepared block size (their buffers are that size);
- `fresh` handling: modules jump to their settings on the first block after `prepare` / `reset`, and glide only
  for changes while playing.

Tests to port (PR7-C `tests/`): `ColourTests`, `GateTests`, `CompressorTests`, `SaturationTests`,
`StereoTests` and the latency tests in `ProcessorTests` (+ `Latency.h`). Most drive the whole PR7-C processor,
so they'll need adapting to PR7-S's engine; the measurements they make (frequency responses, gain reduction at known
levels, harmonics, mid/side levels, defaults bit-exact, no clicks on switching) are what matter. Test names must be
plain ASCII.

## Where it goes in PR7-S

PR7-S's channel signal path today (CLAUDE.md, "The channel EQ (0.43.0)"): **Pre** (pre gain, phase, cuts) before
the pre-fader inserts, the **EQ** after them, then the pre-send copy and the fader. Frozen tracks skip both. Each
track's settings are plain data on `Track` (like `Track::eq`), saved in the song XML when not default, restored by
undo, taken by track presets; `Project::masterEq` for the master. The engine designs per-track state in `update`,
and again in `prepare` at a new rate. Follow the same pattern for the strip (e.g. `Track::strip`).

Cubase's Channel Strip sits with the EQ and its modules can be reordered. PR7-C's order is fixed by the owner's
decision. Ask which they want here.

## Decisions for the owner (ask; don't guess)

1. **Delay compensation:** build it first (recommended), or skip oversampling in the strip?
2. **Which modules,** and whether the order is fixed (as PR7-C) or reorderable (as Cubase).
3. **The UI:** where the strip shows (the mixer strip, the Inspector, the channel settings window) and how much
   of PR7-C's look (knobs with light rings, the console keys, the finishes) comes with it. Render every visual
   change and show the owner.
4. **Presets:** strip presets of their own, inside PR7-S's track presets, or both; and whether to bring over
   PR7-C's 179 factory presets (built for the whole plugin: their EQ / HPF / limiter parts would need mapping onto
   PR7-S's EQ, or dropping).
5. **PR7-C's future** once the strip is in: keep it (it's still the console sound in Cubase and BeatMaker, where
   the owner also works), freeze it, or retire it.

## Things PR7-C learned the hard way

- **Stepped ranges** must snap from 0 (`steppedRange` in PR7-C's Parameters), never JUCE's
  `NormalisableRange (min, max, step)`: on Apple silicon a fused multiply-add made 0 dB read 2e-7, so "off" bands
  never switched off. (PR7-S's CI skips macOS, but the rule costs nothing.)
- **Compression in presets:** after 0.4.5 the owner heard everything pumping. Releases under 150 ms with low
  thresholds on FET / MODERN / VCA swung 4-9 dB per beat on a drum mix; PR7-C 0.4.6 retuned them (releases mostly
  200-400 ms, thresholds 2-4 dB higher). Keep any strip presets gentle.
- **Limiter make-up:** PR7-C's MAKE UP comes after the limiter (ceiling = THRESHOLD + MAKE UP); its masters once
  peaked at +5 dBFS. Not moving, but worth knowing if a limiter is ever added.
- **CPU:** PR7-C per instance (2.1 GHz core, 48 kHz stereo): 0.06% idle, 2.9% with everything on; SATURATION is
  the heaviest (two tanh curves at 4×). Only compute what's in use; prime filters at switch-on rather than run them
  while off.
- Every DSP behaviour is **our own design** (modelled on a classic British console channel; MODERN inspired by a
  modern studio compressor; saturation inspired by a harmonics generator): amounts are our guesses, never tuned by
  ear. Say so to the owner.

## Names

No trademarked names or branding on modules or controls: not the console's or its maker's, not the reference
compressor's or saturator's, not "TMT" (Tolerance Modelling Technology). Describe things as "modelled on" or
"inspired by". The owner's reference manuals are someone else's copyrighted documents and are never committed.
