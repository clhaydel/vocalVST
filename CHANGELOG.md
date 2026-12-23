# Changelog

Harsh Vox uses [semantic versioning](https://semver.org). While the plugin is in active revision (0.x):

- **0.MINOR.0**: a round of revisions (new options, module changes, preset changes).
- **0.x.PATCH**: fixes only, no change to sound or parameters.
- **1.0.0**: first stable release. After that, a parameter or preset change that alters saved projects
  bumps MAJOR.

The version lives in one place: `project(HarshVox VERSION x.y.z)` in `CMakeLists.txt`. It feeds the plugin
binary, the version shown in the UI, saved state, and the name of the Windows zip. To release, bump that
line, add a section here, commit, and push a matching tag (`git tag v0.3.0 && git push origin v0.3.0`).
CI refuses a tag that doesn't match the CMake version and uses this file's section as the release notes.

## [0.9.0]

### Added
- **Threshold Gate module**: passes the voice only while it reaches the threshold; below it you hear
  silence or a faint trace.
  - **Threshold**, **Hold**, **Release** and **Range** on the bay (Range defaults to -40 dB, a faint trace;
    -80 dB is true silence). **Hysteresis**, **Attack**, **Detect**, **Mode**, **Snippet** and **Chance**
    in the selected-module section.
  - **Detect: Dry** opens on the dry voice wherever the gate sits in the chain; **Local** opens on this
    slot's own input, i.e. on what the bays before it did.
  - **Mode: Snippet** passes one fixed-length slice (10-500 ms) per onset: after a slice it re-arms when
    the level dips Hysteresis dB below its recent peak, so you get about a slice per syllable even in
    connected speech that never falls below the threshold.
  - **Chance** lets each opening (a phrase in Gate mode, a slice in Snippet mode) through with a probability
    set by the plugin's Seed, so renders repeat.
- **Cut-Up Throat** factory preset: Overload into the gate in Snippet mode at 70% chance.

## [0.8.0]

### Added
- **Starved Fuzz module**: an under-powered, over-driven fuzz stage, the other reading of the
  power-electronics reference.
  - **Starve** lowers the "battery": small signals stop conducting (quiet input and decays sputter) and the
    clipping ceiling drops.
  - **Bias Drift** / **Recovery**: loud input charges a bias offset that pushes the stage off centre
    (one-sided buzz, a thump, brief blocking after a loud hit) and bleeds away over 5-200 ms.
  - Gain (on the bay with Starve, Bias Drift, Recovery); Hardness, Tone (2.5 kHz boost before the stage),
    Sub Cut, React Amt / Thr in the selected-module section.
  - Compared with Overload it is darker, spikier and more broken up; Overload is the denser, brighter wall.
- **Dying Battery** factory preset (Starved Fuzz alone, at its defaults).

### Fixed
- **Overload turned background noise into a constant wall.** At 50+ dB of gain the room noise between
  phrases clipped to full level. Overload now has a **Gate** (default -40 dB, keyed from the dry voice), so
  the gaps go silent. Sessions saved with 0.7.0 load with the gate open (-80 dB) and sound as before.

## [0.7.0]

### Added
- **Overload module**: the voice slammed through up to three stacked, lopsided clipper stages, each with a
  low cut and a presence boost in front of it. Built to match the harsh, square-wave vocal wall in a
  power-electronics reference: with the defaults, its tone balance on a spoken test voice lands within about
  2 dB of that recording in the 1.5-3.5 kHz, 5-8 kHz and 10-15 kHz bands.
  - Controls: Gain, Hardness, Asymmetry, Presence (on the bay); Stages, Pres Freq, Low Cut, Tone,
    React Amt / Thr (in the selected-module section).
  - Nothing matches its output level to the input, so louder screaming stays a solid wall at the ceiling.
  - Clipping keeps a sung note's pitch. For a pitchless scream, put Fry Gate or Period Doubler in front.
- **Power Electronics** factory preset (Overload alone, at its defaults).

## [0.6.0]

### Changed
- **Selected-module section**: the MODULE selector dial is gone (change a module by clicking its name
  plate in the chain, or a send's button on the splitter). The power toggle is gone too; each bay's PWR
  button is the one power control. MIX and OUTPUT are larger and fill the left plate.
- **Bay units**: the pull handle is removed, and a switched-off unit now dims across its whole face,
  name plate and bottom strip included (the PWR button stays readable).
- The bay PWR buttons and the POWER lamp are a deeper amber.

## [0.5.0]

### Changed
- **The chain has 6 bays instead of 8**, so the bays are wider and their lettering, knobs and readouts
  are larger. The selected-module section below is unchanged.
  - Sessions and presets that used bays 7-8 load with their modules packed into bays 1-6 in chain order
    (mod targets follow). If more than six bays were in use, the modules after the sixth are dropped.
  - Parameter IDs are unchanged; bays 7-8 keep their (unused) parameters so automation and the splitter
    sends (V1-P2) still line up.
- **Title bar removed.** Its jobs are covered by the row below it: the PROGRAM window opens the preset
  menu, which now also has Init, Roll a random Seed and About; PREV / NEXT step presets; STORE saves.
  The limiter bell went with it.
- **Shorter master section**: thinner VU meter frames and a lower plate.
- **Bay units**: the MIX knob is gone (mix is in the selected-module section); the power toggle is now
  a lit PWR button that glows while the module is on, replacing the red lamp on the name plate.

## [0.4.0]

### Changed
- **New panel finish: slate-blue field hardware**, matching the edited reference mock-up.
  - Slate-blue enamel; each section is a separate screwed-on plate on a painted frame.
  - Dark title bar: the Harsh Vox name, a PROGRAM preset field with up / down steppers, and icons for
    save, reset to Init, random Seed, limiter activity (bell), the preset menu and About.
  - Top row: the Static Ruin mark (replaces the "MASTER CONTROL" label), a worn steel nameplate, chrome
    PREV / NEXT buttons, a backlit PROGRAM LCD, STORE and the POWER lamp.
  - Cream knurled knobs with dot scales; a black multi-turn Seed dial in a tick ring.
  - The INPUT and MOD VIEW switches carry their name above the switch.
  - Empty bays are screwed blanking plates; the MODULE selector is a knurled ring round a cream knob.
  - The selected-module section is split into two plates; the scopes sit on their own plate with
    captions on black tags.
- Panel lettering now uses IBM Plex Sans Bold (OFL); the nameplate uses Plex Sans Condensed.
- The LIMIT lamp moved to the title-bar bell icon.

## [0.3.0]

### Changed
- **New interface: military field-hardware styling.**
  - The panel: khaki enamel, black fluted bakelite knobs with painted scales, bat toggle switches, jewel
    lamps, cream VU meters for input and output, a preset drum behind a PROGRAM window, and an engraved
    data plate.
  - Module bays: modules are plug-in units with thumbscrews, a name plate and a pull handle; empty bays
    have blanking plates.
  - Lower section: a rotary MODULE selector, two green-phosphor CRT scopes, and V/F/P classifier lamps.
  - The paint finish uses CC0 photo textures (ambientCG): relief, chips, scratches, grime, fingerprints
    and rust. It is cached per window scale.
- **Resizing:** the panel now scales as one piece with a fixed aspect ratio, from 900 x 561 to
  2440 x 1520 (default 1220 x 760). It no longer reflows.
- Fonts: panel lettering now uses IBM Plex Sans Condensed / Plex Mono (OFL).
- The preset menu has a "Save preset..." item. The STORE button saves too.

### Added
- **Organic Carrier Vocoder: Analyze (Dry / Local)**, default Dry, so existing presets are unchanged. Local
  takes the vowel shape (LPC tract), its loudness and the envelope that drives Density/React from the
  slot's own input, so modules before it shape the result. Dry uses the shared analysis of the plugin
  input, as before. Pitch Lock always uses the shared pitch tracker. Local costs about +0.8% CPU per Carrier.

## [0.2.0]

### Added
- **Input Mode (global): Stereo / Mono, default Stereo.** Stereo keeps left and right separate through
  every slot and the global dry path. Mono sums the input first (the 0.1.0 behaviour). Analysis always
  uses the mono sum. Presets don't change it. Stereo roughly doubles per-module CPU, because each module
  runs once per channel.
- The version number is shown in the UI, next to the latency readout.

### Changed
- **Static Ruin logo** in the header is larger and at full brightness, matching the house layout.
- **Organic Carrier Vocoder: Ping Decay** range is now 0.2–2 ms (was 0.2–20 ms). The old 50% point
  (2 ms) is the new maximum. Default 1 ms (was 2 ms). Saved projects with a decay above 2 ms load at 2 ms.
- **Saliva Clicks** now outputs the clicks alone, so Mix 100% means clicks only and Mix sets the
  voice/click balance. Before, the module added its clicks on top of the voice, so the dry voice was
  always present. *Gagged* and *Swallowed Tongue* were rebalanced to sound as before (Saliva Mix 50%,
  +6 dB on Saliva and on the slot before it). For a 0.1.0 voice + clicks sound, use Mix 50% and Output +6 dB.
- Windows build artifacts and release zips include the version: `HarshVox-<version>-windows-x64-vst3.zip`.

## [0.1.0]

- First release: 13 modules, 8 reorderable slots plus splitter sends, 4 modulation slots, 14 factory
  presets, preset export as code.
