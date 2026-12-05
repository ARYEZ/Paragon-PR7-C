# Changelog

Each version's notes appear on its GitHub Release page.

## 0.5.3

- **The header shows the PR7-C mark alone**, at the left where the word PARAGON was: PARAGON is off every family app's header (the owner's choice). The plug-in's name (how DAWs find it) and the pedal's badge are unchanged.

## 0.5.2

- **CHECK FOR UPDATES works when GitHub is asked too often.** GitHub answers its update address only 60 times an hour per internet connection, and every Paragon app and plug-in on the computer (and PR7-U, which asks for all of them at once) counts against the same 60, so the check stopped at "GitHub answered 403 (asked too often)". When GitHub's API says no, the newest release is now read from GitHub's web pages instead (its page, its files list, and every newer version's notes from its CHANGELOG.md), which that limit doesn't cover (`Updates.cpp`, the family's copy).

## 0.5.1

**CHECK FOR UPDATES**, as in the studio (PR7-S 0.296.0 to 0.299.1): PR7-C can now find, download and install its own new versions. The sound is unchanged from 0.5.0.

- **The settings gear** has a new Updates section: **CHECK FOR UPDATES** asks GitHub (in the background: the audio is never touched). It shows **UP TO DATE**, or **"x.y.z IS READY"** with the notes of every version since yours and three choices: **UPDATE**, **DOWNLOAD ONLY** and **LATER**.
- **A quiet check**: when you open PR7-C's window, at most once a day, it asks GitHub too. It shows nothing: if a new version is out, **the gear lights up** orange and its menu says "x.y.z IS READY". Untick "Check once a day when opened" in the gear's menu to stop it.
- **Downloading** goes into Documents\Paragon\Paragon PR7-C\Updates, with a progress bar and CANCEL. A download that fails or stops short is deleted.
- **UPDATE**: a plug-in can't replace itself while the DAW has it loaded (Windows locks the file). So UPDATE downloads and unpacks the new version, then starts a small helper that waits for your DAW to close and copies the new Paragon PR7-C.vst3 over the old one. The window says **"THE UPDATE INSTALLS WHEN YOU CLOSE <your DAW>"**. Nothing is restarted: the next time you open the DAW, it's the new version.
  - On Windows the helper shows **a small black window** while it waits. Leave it open: it closes itself once it has copied. Closing it cancels the update.
  - If PR7-C is in a folder you can't write to without administrator rights (C:\Program Files\Common Files\VST3 usually is), it says so and opens the folder with the new version, for you to copy over by hand once the DAW is closed.
- **After the update**, the first time you open PR7-C it says **"UPDATED TO x.y.z"**, once. If the version didn't go up, it says the update didn't install and points you to "update log.txt" in the Updates folder, where the helper writes what it did.
- **DOWNLOAD ONLY** downloads and unpacks it, and shows you where, to copy in yourself.
- **What I couldn't check here:** the swap itself inside a real DAW on Windows. The checking, the downloading code, the unpacking and the helper's waiting and copying are tested here on Linux, and the helper is the one the studio already uses on your PC. **0.5.1 itself has to be installed by hand**, as before: the button first works when 0.5.2 comes out.

## 0.5.0

**Two finishes, OBSIDIAN and AURORA**, as on every PR7 now (your decision for the whole family, from PR7-G 0.60.0 and PR7-B). The sound is unchanged from 0.4.7.

- **OBSIDIAN** is the pearl black unit (Pearl Black renamed), and it's now **the default**.
- **AURORA** is the pearl white unit with neon rings (Pearl White + Neon renamed).
- Both have black keys and knobs in neon pink-to-orange rings.
- **Pearl White, with dark key edges and plain orange knob rings, is gone.** If you were on it, or never picked a finish, PR7-C now opens in Obsidian (Pearl White used to be the default). If you picked Pearl Black, it's Obsidian; if you picked Pearl White + Neon, it's Aurora.
- The settings gear's FINISH list has just the two: OBSIDIAN and AURORA.
- **AURORA is 10% less bright than the old pearl white** (as on PR7-B, where full white was too much to look at for long). Every module's pearl plate, its shine and highlights included, is drawn at 90% of its old brightness: pure white becomes 230 out of 255, still clearly a white unit, without the glare.
  - The lettering, the neon rings, the keys, the knobs, the fader, the lamps, the meters and the screens keep their own colours, so they stand out a little more.
  - OBSIDIAN looks exactly as Pearl Black did, pixel for pixel.

## 0.4.7

**A new look for Pearl Black and Pearl White + Neon: black keys and knobs in neon rings** (your design, from PR7-G 0.59.0). The sound is unchanged from 0.4.6.

- On Pearl Black and Pearl White + Neon every key and knob is now black, as on Pearl White, and the pink-to-red-to-orange neon moves to the rings round them: each key's edge, and each knob's ring of light (pink at its left end through orange at its right).
- The fader cap is chrome on every finish, as on Pearl White (it was a neon key on these two finishes).
- Lit keys glow orange on every finish (on the neon keys they were pale gold).
- Pearl White hasn't changed at all.

## 0.4.6

**Gentler compression in the presets, and the mastering presets no longer clip.** The controls and the modules themselves are unchanged from 0.4.5.

- **Gentler compression in the factory presets: no more pumping.** You heard everything pumping, and measuring every preset on a hot drum-and-music mix showed why: low thresholds (lots of compression) with fast releases (80 to 150 ms) on the hardest-reacting characters (FET, MODERN, VCA), so the level ducked on every hit and swung back before the next. Across the presets the average swing was 4.6 dB per beat; it's now 2.9 dB (mix bus presets about 2 dB, masters about 1.6 dB), and the compression itself is about half what it was (4.8 to 2.6 dB on average).
  - Thresholds are 2 to 4 dB higher (make-up lowered to match, so levels stay about the same), releases are at least 150 ms (most 200 to 400 ms, so the level settles instead of bouncing back), and the steepest ratios are lower (6:1 or 8:1 down to 4:1 to 6:1).
  - Room Mics Crush and Drum Bus Smash still pump (that's their job), a little less hard.
  - The compressor itself is unchanged: making its fast-release behaviours gentler was tried and barely helped, so the fix is in how the presets set it.
- **Fixed: the mastering presets went over 0 dBFS.** The limiter's MAKE UP comes after it, so its ceiling is THRESHOLD + MAKE UP; the masters were set to -1 dB threshold with 2 to 6 dB of make-up, putting peaks at +1 to +5 dBFS (clipping on export). They now push into the limiter instead, with the ceiling at -1 dBFS (-1.5 for Streaming Safe), and the genre and signature masters push a little less (1.5 to 4 dB instead of 2 to 6).

## 0.4.5

**New: synths & keys presets for every genre and signature sound.** The sound and the controls are unchanged from 0.4.4.

- **Synths & keys presets for every genre and signature sound.** Each of the 17 sets now has a seventh part in bank D, at the same number as the rest of its set: **D11 to D19** (Modern Metal Synths ... Industrial Synths) and **D31 to D38** (Ethereal Djent Synths ... Polished Nu Metal Synths). 179 factory presets in all.
  - They treat synths and keys as a layer behind the guitars and vocal: low end and low mids cleared for the bass and guitars, a gentle compressor to keep them even, presence and air that rise with the style's brightness, saturation that follows its grit, and the most width in each set (with the lows kept centred).
  - Like the other parts, they're our own starting points, not tuned by ear yet.

## 0.4.4

**Tracks stay in time, and PR7-C is much lighter on the computer.** The sound and the controls are otherwise unchanged from 0.4.3.

- **Tracks stay lined up in time, whatever is switched on.** SATURATION and THD work at a higher internal sample rate (so their harmonics don't fold back as harsh aliasing), and the filters that make that possible delay the sound by about 0.1 ms. Before, that delay came and went as you switched them on and off, and the DAW wasn't told: on the same sound across two tracks (a snare top and bottom mic, a parallel copy), that could thin out the highs. Now PR7-C always delays the sound by the same 7 samples (0.15 ms at 48 kHz) and tells the DAW, which lines everything up. You won't hear the delay itself.
- **Much lighter on the computer.** An idle PR7-C (its defaults) now uses about an eighth of the CPU it did, and one with everything on about 40% less. SATURATION was the heavy one; it no longer works out curves it isn't using, and SATURATION and THD no longer keep their filters running while off (they warm up instantly from the last moment of audio when switched on, so there's still no click).

## 0.4.3

**New: 162 factory presets.** The sound and the controls are unchanged from 0.4.2.

- **162 factory presets, filed like PR7-X's.** Seven banks: **A** Drums, **B** Bass, **C** Guitars, **D** Synths & Keys, **E** Vocals & Voice, **F** Mix, **G** Mastering.
  - **01 to 10** in each bank: single presets (Kick Punch, Snare Crack, Bass Growl, Clear Lead Vocal, Mix Bus Console Glue, Master Loud...). The 16 old ones are here, renamed and filed.
  - **11 to 19: nine genres** (Modern Metal, Metalcore, Djent, Nu Metal, Argent Metal, Hard Rock, Grunge, Symphonic Metal, Industrial), and **31 to 38: eight signature sounds** (Ethereal Djent, Dark Synth Metal, Raw 90s Nu Metal, Clean Prog Djent, Cinematic Post-Hardcore, Swedish Melodic Death, Early 2000s Metalcore, Polished Nu Metal). Each has a preset for the vocal, drums, guitars, bass, mix and master, at the same number in each bank, so a whole song can start from one style.
  - The list has a submenu per bank, and Genres and Signature Sounds submenus with each style's six parts together. The header shows the slot, e.g. "A11  Modern Metal Drums".
  - They're our own starting points, not anyone's settings, and haven't been tuned by ear yet.

## 0.4.2

**New: a fourth compressor character, MODERN, and EDGE on the SC FILTER.** Everything else is unchanged from 0.4.1.

- **A fourth compressor character: MODERN.** Our own design, inspired by a well-known modern studio compressor:
  - Very gentle, long knees at low ratios (it eases in as you drive it harder), steeper ones in the middle, a smooth optical feel around 10:1, and near brick-wall limiting at the top.
  - A faster attack than the others, and a release that lets go quickly out of heavy compression, then slows.
  - **Its own distortion lever: CLEAN, 2ND or 2+3.** 2ND adds warm, tube-like 2nd harmonic; 2+3 adds 2nd and 3rd, rounding the peaks like tape. A touch at all times, more the harder it compresses.
- **EDGE** on the SC FILTER: the gate and compressor listen harder to the harsh upper mids (around 6 kHz), so they clamp down on a piercing vocal or an edgy guitar. The audio itself isn't filtered.

## 0.4.1

**Look fixes from your first test of 0.4.0.** The sound is unchanged.

- **Menus and dialogs** (the preset list, the "…" menu, the settings gear, SAVE) are now black with white lettering, instead of grey-blue.
- **The meters** now run orange at the bottom to hot pink at the top, like the buttons, instead of white and yellow. The small GR / COMP / LIMIT meters match. Going past digital full scale still lights OVL.
- **The fader cap** is now the same pink-red-orange as the buttons (on Pearl Black and White + Neon), with a pale line across it to read the level.
- **Pearl Black is darker**, using the exact black of the PR7-G black unit.

## 0.4.0

**New: every module works now, and presets.** The saturation, the console colour (THD, V GAIN and the 72 console channels), the stereo tools (mono maker, stereo width, stereo modes) and factory and user presets. Everything new is off by default, so a fresh PR7-C still leaves your audio untouched.

- **The saturation works.** Our own design, after the idea of a harmonics generator:
  - **DRIVE** (0 to +24 dB) pushes the sound into the saturation. The level stays the same, so it changes the colour, not the loudness. At 0, normal levels are only lightly coloured.
  - **HARMONICS** (where the concept had TONE): turn left for 2nd-harmonic warmth (valve-like), right for 3rd-harmonic grit (transistor-like), or anywhere between.
  - **VCA CLIP** flattens the loudest peaks harder, for crunch.
  - **MIX** (a small knob under VCA CLIP) blends in the dry sound, for parallel saturation.
  - It runs at four times the sample rate, so driving it hard doesn't add harsh aliasing. While it's on, that delays the sound by about 0.1 ms, far too little to hear.
- **The console colour works** (FILTERS / TONE). Our own design:
  - **THD** adds the console's own gentle harmonics: barely there at normal levels, more as you run it hot, like a real console's amplifiers. The level stays the same.
  - **V GAIN** adds the console's noise floor: hiss (different on each side) and a little mains hum. Off by default.
  - **The channel knob** picks one of **72 console channels**, each with its own tiny, fixed differences in the EQ, filters, THD and noise. LEFT shows the left side's channel; the right side uses the next one, so left and right are never quite identical, like a real stereo pair on a console. **Channel 1 is the exact design.** Defaults: 1 / 2.
  - The FILTERS / TONE lamp switches all of it off: both sides are then the exact design.
- **The stereo tools work.** Our own design:
  - **MONO MAKER** (20 to 500 Hz) folds everything below its frequency to mono, for a solid centre and tight low end. Above the frequency, the stereo image is exactly as it was.
  - **STEREO WIDTH** (0 to 200%): 0 is mono, 100 as it was, 200 twice as wide. The centre is never touched, so it always sums to mono the same.
  - Both are off by default.
- **STEREO MODE works.** **ANALOG** (the default): the right side uses the console channel next to the left's, so the sides differ very slightly. **DIGITAL**: both sides use the left's channel, so they're treated identically.
- **RANDOM CH.**: **ONE** moves this PR7-C to a random console channel no other PR7-C in your session is using. **ALL** gives every PR7-C in the session its own new channels, like tracks on a real console.
- **Presets.** 16 factory presets as starting points (vocals, drums, bass, guitars, piano, mix bus, master, console character, lo-fi), and your own:
  - **◀ ▶** step through them; **click the name** for the full list.
  - **SAVE** stores the current settings under a name of your choice. Your presets are files in Documents/Paragon PR7-C/Presets, so you can copy them to another computer.
  - A **\*** after the name means you've changed something since loading it.
  - The **…** menu: back to the default settings, delete one of your presets, or open the presets folder.
  - Loading a preset leaves the fader, the console channel, LISTEN and MUTE as they are, as they belong to the track rather than the sound.
- **Cleaner FET compression.** The FET character's grit is now worked out at twice the sample rate, so pushing it hard on bright sounds no longer adds faint, out-of-tune tones (aliasing). The grit itself sounds the same; VCA and OPTO are untouched.
- The gate's FAST / MED / SLOW keys no longer have tooltips saying they don't work yet. They always worked.
- On Macs, every knob's 0 is now exactly 0. A rounding difference on Apple processors left the EQ gains a hair off 0 dB (far too little to hear), which kept all five bands running at their defaults.

## 0.3.0

**New: the dynamics.** The gate / expander, the SC FILTER, the compressor and the limiter all work now. Everything new is off by default, so a fresh PR7-C still leaves your audio untouched.

**Still to come:** saturation, the console colour (THD, V GAIN, the channel numbers), the stereo tools (mono maker, width, stereo modes) and presets. Their controls are on the panel but don't do anything yet.

- **The compressor works.**
  - THRESHOLD, and a RATIO from **SOFT** up to ∞. SOFT squeezes gently on quiet parts and firmer on peaks.
  - **ATTACK**, **RELEASE** and **MAKE UP**, and **AUTO**, which lets go quickly after short peaks and slowly after long compression, so it doesn't pump.
  - Three characters: **VCA** (clean and precise), **OPTO** (smooth, with a soft knee and a release that stretches the longer it works) and **FET** (fast and aggressive, with a touch of grit when it works hard). These are our own designs, not copies of any particular unit.
  - **LINK** (on by default) turns both sides down together, so the stereo image stays put.
  - With the HPF / LPF switch on **SC**, the compressor listens through the filters, so a big kick drum doesn't make the whole mix duck. The audio itself isn't filtered.
  - The **COMP** meters in the meter window show how much it's turning down. The meter under COMP shows the reduction on the left and the make-up gain on the right.
- **The limiter works:**
  - THRESHOLD is a ceiling that nothing gets past (−20 to 0 dBFS). MAKE UP raises the level, and the ceiling with it.
  - MIX blends in the dry sound. Below 100%, some of the original peaks come back through.
  - Three modes: **BRICK**, a hard ceiling; **SOFT**, which eases in from 3 dB below the threshold and lets go gently; and **AUTO**, which lets go quickly after short peaks and slowly under steady limiting.
  - It has no look-ahead, so it adds **no delay** to the track. The trade-off: when it's limiting hard, the very start of each peak is squared off slightly, as on a hardware limiter.
  - **LINK** now works for the limiter too. The **LIMIT** meters show how much it's turning down.
- **The gate / expander works:**
  - THRESHOLD, with **−30** for quiet material, and RANGE: how far it turns down when closed.
  - As a **gate** it opens and shuts, with a 3 dB margin so it doesn't chatter on notes sitting at the threshold. With **EXP** it's an expander: quiet parts are turned down gradually, by the RATIO.
  - **FAST / MED / SLOW** set how quickly it opens. **HOLD** keeps it open after the sound drops. **RELEASE** sets how long it takes to close: quick at first and then easing off, or at a steady rate with **LINEAR**.
  - **LINK** covers the gate too. The **GR** meters show how much it's turning down.
- **The SC FILTER works:**
  - An HPF and LPF on what the gate and compressor listen to. The audio itself isn't filtered.
  - **HIGH Q** makes the filters resonate, so the gate or compressor focuses on the frequencies at the cutoff (a kick's thump, say).
  - **LISTEN** lets you hear what they hear while you set it up.
- **Fixed:** at the start of playback, the filters and EQ faded in over a few milliseconds instead of starting at their settings.

## 0.2.0

**Still to come:** the compressor, limiter, gate, saturation, console colour, stereo tools and presets. Their controls are on the panel but don't do anything yet.

- **The full panel, laid out as in the concept design.** Every module is drawn with all its knobs, keys, lamps and switches. Most don't do anything yet: each comes to life in its own step (hover over one to see which).
- **Changes from the concept:**
  - The EQ has five bands: LF is new, on the panel that was blank.
  - GATE: FAST / MED / SLOW set the attack, and the knob beside RELEASE is HOLD.
  - COMP: RATIO has a SOFT position at the bottom, and there's a MAKE UP knob.
  - V GAIN is the console's noise, from OFF up.
- **The EQ works:** five bands, each ±15 dB.
  - **HF**, **LMF** and **LF** switch between a shelf and a bell (the SHELF key and the curve key do the same thing).
  - **HMF** and **MF** are bells with a Q knob.
  - Like a console EQ, the bells are broad for small boosts and cuts, and get narrower as you push them harder.
- **The HPF and LPF work** (12 dB an octave; HPF 20 Hz–2 kHz, LPF 1–20 kHz). The IN / POST / SC switch moves them:
  - **IN:** at the input.
  - **POST:** after the compressor and EQ.
  - **SC:** out of the audio, ready for the gate and compressor to listen through once those are built.
- Everything glides when you move it, so turning, switching and sweeping never click.
- **Working now:**
  - **INPUT** (the top knob, -24 to +12 dB) sets the level into the strip.
  - **Ø** flips the polarity, and **MUTE** silences the output. Both glide over 20 ms, so they never click.
  - **OUTPUT TRIM** (±12 dB) and the **channel fader** (+10 dB down to silence at the bottom) set the output.
    - OUTPUT LEVEL from 0.1.0 *is* the fader now, so your old setting carries over.
  - Turning a working knob or the fader shows its value. Hold Shift while dragging for fine control.
  - **The meter window:** input and output, left and right, read like a console. 0 is the nominal level (-20 dBFS), and +20 is digital full scale.
    - **OVL** lights if the signal ever goes past full scale.
    - The highest peak stays lit until you click the round button between IN and OUT, which also clears OVL.
  - **Finishes:** Pearl White, White + Neon or Pearl Black (now near black, like the PR7-G black unit), from the settings gear. Your choice is remembered for every PR7-C.

## 0.1.0

- **The start of Paragon PR7-C, the channel strip.** This is a skeleton to build on, not a usable strip yet:
  - It's a true-stereo plugin (or mono on a mono track) with its own name and ID, so it sits alongside PR7-G, PR7-B and PR7-V in your DAW.
  - **OUTPUT LEVEL** (-24 to +12 dB) and **input and output meters** work. Everything else passes through untouched.
  - The window shows where each module will go, laid out as in the concept design.
- The modules come next, one at a time: EQ and filters, then the compressor, limiter, gate, saturation, and the stereo features.
