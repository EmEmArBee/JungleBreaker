<p align="center">
<img src="art/jungle_breaker_logo.png" alt="Jungle Breaker" width="260">
</p>

<h1 align="center">JUNGLE BREAKER</h1>
<p align="center"><b>A breakbeat slicer, sampler and mangler firmware for the M-VAVE FM-1.</b><br>
JUNGLE - DRUM &amp; BASS - BREAKCORE</p>
<p align="center">by <b>drag0n</b> · based on <a href="https://github.com/FLEXOR-R/loaf-breaker">LOAF BREAKER</a> and <a href="https://github.com/profikid/fm1-break-choppah">CHOPPAH</a></p>

<p align="center">
<a href="../../releases"><b>Download the firmware</b></a> ·
<a href="https://ememarbee.github.io/JungleBreaker/"><b>Break loader (web)</b></a> ·
<a href="#controls">Controls</a> ·
<a href="#building">Building</a>
</p>

<p align="center">
<img src="docs/jb/boot-glitch.png" width="240" alt="Boot animation">
<img src="docs/jb/boot-logo.png" width="240" alt="Boot logo">
<img src="docs/jb/home.png" width="240" alt="Home screen">
</p>

Jungle Breaker turns the FM-1 into a performance instrument built around one thing: **the break**. A loop is cut into
sixteen slices on the sixteen white keys, the black keys throw effects at it, and everything stays locked to the tempo.
The editable drum machine of the parent firmware is gone; in its place there are more ways to play, sequence and
destroy a break.

## Highlights

- **Five classic breaks built in**, and your own loaded from the browser.
- **Sampler mode**: 80s/90s style "sample start" playing, one start point per key, always in time.
- **On-device editor** for slice points and sampler start points.
- **Beat repeat, GLITCH** (with a pattern editor and a chromatic mode), reverse, half speed, vinyl stop, gate, filter
  and dub throws.
- **Slice sequencer** (2 bars) and a **randomizer** with undo.
- **HAMMERHEAD**: granular chaos, glitches and mutations over the mix.
- **Sixteen ARP effects**, a four-slot master FX chain, CHAOS / SHRED scramblers, two breaks in one loop.
- **A screen that moves**: scrolling colour waveform, screen effects, the ASFALTO skin.

## Contents

- [Playing the break](#playing-the-break)
- [Sampler mode](#sampler-mode)
- [Point editor](#point-editor)
- [Black key effects](#black-key-effects)
- [GLITCH](#glitch)
- [Sequencer and randomizer](#sequencer-and-randomizer)
- [HAMMERHEAD and mixer](#hammerhead-and-mixer)
- [ARP effects](#arp-effects)
- [Scramblers and split](#scramblers-and-split)
- [System and look](#system-and-look)
- [Controls](#controls)
- [Breaks](#breaks)
- [Install](#install)
- [Building](#building)
- [Credits and licence](#licence-and-credits)

## Playing the break

| | | |
|:-:|:-:|:-:|
| <img src="docs/jb/home.png" width="240"> | <img src="docs/jb/slices.png" width="240"> | <img src="docs/jb/key-loop.png" width="240"> |
| **HOME**: the break scrolling by | **HOME held**: the 16 slices and what Jungle Breaker hears in them (Kick, Snare, Hat, Perc) | **White key held**: the slice loops |

- **White keys 1-16** play the slices: on the next snap point while playing, at once while stopped.
- **Hold a key** to loop its slice, then **K1** LENGTH, **K2** PITCH, **K3** MODE, **K4** DECAY.
- On HOME, **K1** GATE, **K2** break low-pass, **K3** break high-pass, **K4** pitch BEND.
- **K4 BEND** has three behaviours (SYSTEM › SETUP, K2): **TEMPO** (pitch only, stays on the beat), **VINYL** (pitch
  and speed together) and **HOLD** (the pitch stays where you leave it).
- **ALGORITHM** picks the break, **SELECT** sets the tempo.

## Sampler mode

<img src="docs/jb/sampler.png" width="240" align="right" alt="Sampler mode">

**SEL + PLAY** switches it on and off. Each white key now plays the break **from its own start point to the end**, like
a sampler with sixteen start markers. By default the points are the sixteen slices.

- A new key cuts the previous one.
- With PLAY running, keys start on the next **1/16** and the tempo follows without changing the pitch.
- When the sample reaches the end, the normal loop comes back **where it would have been**: you never lose the beat.
- Stopped, the sample plays once and stops.
- By default the sound carries on after you release the key; it can be set to stop on release.

<br clear="right">

## Point editor

**SEL + EDIT** opens it, **HOME** closes it. In normal mode it edits the **slice points**; in sampler mode it edits the
**sampler start points**. The two sets are independent.

| | |
|:-:|:-:|
| <img src="docs/jb/slice-editor.png" width="240"> | <img src="docs/jb/sampler-editor.png" width="240"> |
| Slice points | Sampler start points |

The upper waveform is the whole break, the lower one zooms on the selected point.

| Control | Does |
|---|---|
| White key | Select a point and hear it |
| K1 / K2 | Move it: coarse / fine |
| K3 | Snap to the previous / next hit |
| K4 (sampler) | On release: PLAY ON / STOP |
| SEL + K4 (sampler) | Key start: ON THE 16TH / AT ONCE |
| OCT- | Put the selected point back |
| OCT+ twice | Put all points back |

Press **SAVE** to keep your points (up to 12 breaks).

## Black key effects

<img src="docs/jb/black-keys.png" width="240" align="right" alt="Black key layout">

Held, the black keys act on the break. This is the **CHOPPAH** layout (choose it in ARP › BLACK › PRESET; other layouts
and custom assignments are there too). Keys are listed low to high.

| Key | Name | Effect |
|---|---|---|
| F#, G#, A# (low) | R8 R16 R32 | Beat repeat: K1 RATE, K2 DECAY, K3 PITCH, K4 LEVEL |
| C# | REV | Reverse |
| D# | GLT | GLITCH (see below) |
| F# | HLF | Half speed |
| G# | VNL | Vinyl stop |
| A# | GAT | Gate |
| C# (high) | RND | Random slices |
| D# (high) | FLT | Filter throw |
| F# (high) | DUB | Dub echo throw |

<br clear="right">

| | |
|:-:|:-:|
| <img src="docs/jb/roll.png" width="240"> | <img src="docs/jb/filter.png" width="240"> |
| Beat repeat | Filter throw |

## GLITCH

| | |
|:-:|:-:|
| <img src="docs/jb/glitch.png" width="240"> | <img src="docs/jb/glitch-editor.png" width="240"> |
| GLT held | The pattern editor |

Holding **GLT** runs a glitch pattern over the break: **K1** MODE, **K2** GRID, **K3** AMOUNT, **K4** PATTERN
(eight of them). In **CHROMATIC** mode, the white keys play the slice as notes while GLT is held.

**SEL + GLT** opens the editor. Each white key is a step of the grid; press it to cycle through: clean, stutter 1/32,
stutter 1/64, crush, bend down, bend up, reverse. **K1** pattern, **K2** grid, **K3** amount, **K4** (three clicks)
restores the factory pattern. HOME closes it. An edited pattern plays exactly as drawn.

## Sequencer and randomizer

| | |
|:-:|:-:|
| <img src="docs/jb/sequencer.png" width="240"> | <img src="docs/jb/randomizer.png" width="240"> |
| SEQ: 2 bars of 16 steps | EDIT: the randomizer |

**SEQ** opens the sequencer; press it again for the other bar. The white keys pick a step, then:
**K1** SLICE (hold, loop, a slice, stop), **K2** REVERSE / FLAM, **K3** VELOCITY, **K4** FILTER.

**EDIT** opens the randomizer: **K1** CHAOS, **K2** REVERSE / STOP, **K3** FLAM, **K4** VELOCITY / FILTER.
White key **1** new pattern, **2** undo, **3** keep the groove (kick and snare stay put), **4** back to the plain loop.

## HAMMERHEAD and mixer

| | |
|:-:|:-:|
| <img src="docs/jb/hammerhead.png" width="240"> | <img src="docs/jb/levels.png" width="240"> |
| HAMMERHEAD | Levels |

**LFO** opens the mixer, starting on **HAMMERHEAD**: **K1** CHAOS (granular), **K2** GLITCH chance, **K3** MUTATION
chance, **K4** WET. It works whenever WET is above zero. The other tabs are LEVELS, MASTER, DYNAMICS, FILTERS and
BREAK MIX.

## ARP effects

<img src="docs/jb/arp.png" width="240" align="right" alt="ARP effects">

On the **ARP** page each white key is an effect over everything: DIVE, RISE, RADIO, CRUSH, LO-FI, DIST, RING, CHOP,
GATE, DUCK, PAN, BOOM, JET, and three made for breaks:

- **K&S**: kick and snare stay, the hats are muted.
- **TSSS**: the hats stay, kick and snare are muted.
- **METALIZER**: metallic, Akai-style time stretch.

**K1** amount, **K3** sweep or rate, **K4** latch. ARP also holds the black key settings and MOTION (knob recording).

The **FX** button is the master chain: four slots (filter, crunch, drive, flanger, ring mod, reverb, delay, EQ, tape,
compressor and more).

<br clear="right">

<img src="docs/jb/effects.png" width="240" alt="Master FX">

## Scramblers and split

| | |
|:-:|:-:|
| <img src="docs/jb/split.png" width="240"> | <img src="docs/jb/shred.png" width="240"> |
| SPLIT: two breaks in one loop | SHRED |

**HOME held + SELECT** moves through HOME's tabs: PERFORM, SPLIT, GENERATOR, BRK SEQ, DISPLAY, SPLIT+, CHAOS, CHAOS+
and SHRED. CHAOS scrambles the slices by their role (kick, snare, hat), SHRED fires breakcore moves, SPLIT plays two
breaks in one loop.

## System and look

| | | |
|:-:|:-:|:-:|
| <img src="docs/jb/setup.png" width="240"> | <img src="docs/jb/screen-fx.png" width="240"> | <img src="docs/jb/midi.png" width="240"> |
| SETUP: skins and bend mode | Screen effects | MIDI and tap tempo |

**GLO** opens SYSTEM: MIDI clock in and out (USB and TRS), tap tempo, skins (the screenshots here use **ASFALTO**,
road yellow on asphalt grey), display, screen effects (including **AS LOGO**), lights pulsing with the break's kick,
and reset.

## Controls

<img src="docs/jb/sel-help.png" width="240" align="right" alt="SEL combinations">

| Control | Does |
|---|---|
| PLAY | Play / stop. HOME + PLAY: back to bar 1 |
| SELECT | Tempo (on tabbed pages: the tabs). SEL + SELECT: tempo anywhere |
| ALGORITHM | Break. SEL + ALGORITHM: break from anywhere |
| SEL (tap) | Shows the combinations available |
| SEL + K1-K4 | Four live functions on any page |
| **SEL + PLAY** | **Sampler mode** |
| **SEL + EDIT** | **Point editor** |
| **SEL + GLT** | **GLITCH editor** |
| SEL + SEQ | Copy, then paste the pattern |
| SEL + SAVE | Undo |
| SEQ | Sequencer |
| EDIT | Randomizer |
| LFO | Mixer and HAMMERHEAD |
| ARP | ARP effects, black keys |
| FX | Master effects |
| ENV | Song: patterns in order, builds and drops |
| GLO | System |
| SAVE | Keep settings, patterns and points |

**Factory reset:** GLO › RESET, turn K4 to EVERYTHING, five clicks on K2, then GLO.

<br clear="right">

## Breaks

Built in, two bars each, picked with ALGORITHM: **AMEN**, **FUNKY DRUMMER**, **THINK**, **APACHE** and **HOT PANTS**.

To load your own, open the **[break loader](https://ememarbee.github.io/JungleBreaker/)** in Chrome or Edge with the
FM-1 connected over USB. Drop in a sample, check the slices, preview it as the FM-1 will play it and send it. Your
breaks are added after the built-in ones, in their own area of the flash.

## Install

Download the `jungle-breaker-X.Y.fwsc` file from [Releases](../../releases), then install it with fm1-base's web
installer or:

```
python3 base/tools/fm1_install.py jungle-breaker-X.Y.fwsc
```

Installing is at your own risk. See [docs/FLASHING.md](docs/FLASHING.md) for recovery. If your FM-1 runs M-VAVE's
FM1 Open firmware, restore the original M-VAVE firmware first.

## Building

GitHub Actions builds the firmware on every push to `main` and publishes a release. Locally:

```
scripts/bootstrap.sh    # once: fm1-base, JieLi toolchain, SDK files, Python packages
./build.sh test         # engine tests, no toolchain needed
./build.sh --host       # host simulator: app/build/host/jungle-breaker_host
./build.sh              # the firmware
```

The screenshots in this page come from the host simulator.

## Licence and credits

MPL-2.0 ([LICENSE](LICENSE)).

- **Jungle Breaker** by drag0n.
- **[LOAF BREAKER](https://github.com/FLEXOR-R/loaf-breaker)** by FLEXOR, the firmware this is forked from.
- **[CHOPPAH](https://github.com/profikid/fm1-break-choppah)** by Laurens Profittlich, the chopper at its heart.
- **[fm1-base](https://github.com/charlesvestal/fm1-base)** and
  **[felucca-bsp](https://github.com/hugelton/felucca-bsp)**, from [Felucca](https://github.com/hugelton/Felucca) by
  Leo Kuroshita (Hügelton Instruments).

M-VAVE and FM-1 are trademarks of their owners. Jungle Breaker is not affiliated with M-VAVE or with the authors above.
