# SPAMPY 37

![SPAMPY 37](spampy37-cover.png)

**SPAMPY 37 r10.9** is a custom performance firmware for **SMK-37 Elite** and **SMK-37 Pro**, designed for **Synthwave / 80s** sounds, performance and visual identity.

## Installation

Install with **M-Flasher**.

- Use `SPAMPY-37-ELITE-r10.9-K1-ANTI-CLICK.fwsc` only on SMK-37 Elite hardware.
- Use `SPAMPY-37-PRO-r10.9-K1-ANTI-CLICK.fwsc` only on SMK-37 Pro hardware.
- Back up the device with M-Flasher before updating.
- This release serial is **r10.9**.

## Core

- 16-voice polyphony.
- Five playable tracks: four instrument tracks plus one Drum track.
- Projects, tracks, sounds, kits, controller assignments, pad lights and system settings are retained after power-off.
- 178 melodic factory presets across 12 active engines, plus 24 drum sounds in the NEON 80S Drum Kit.

**Access:** Select a track from the Tracks screen; browse sounds from Home or Tracks with the preset control. Select the Drum track for drum sounds.

## Sound Engines

| Engine | Presets |
| --- | ---: |
| ANALOG | 25 |
| DIGITAL | 24 |
| PHASE | 6 |
| LOFI | 5 |
| SAMPLE | 4 |
| TRIO | 14 |
| FM6 | 22 |
| MORPH | 13 |
| PROPHET | 38 |
| CZ-1 | 4 |
| OBERVAVE | 15 |
| DRONE | 8 |

The library includes **Grand Pno, Dusty Pno, Vibes, Lofi Flute, DX Rhodes, Wurli, M1 Piano, FM Grand**, synth pads, basses, leads, bells, brass, strings, FM sounds and ambient textures.

## Presets and Editing

- Edited preset copies use a red-dot marker and never replace the original factory sound.
- A red-dot copy can be deleted without deleting its original.
- `ENV OVR` adds Attack and Release control on compatible engines; switching it OFF restores the original envelope behaviour.
- Every drum sound has independent Tune, Decay and Body control.
- Loudness can be enabled separately per sound or drum kit; the yellow dot shows that it is active.

**Access:** Hold `KNOB BANK / SAVE` for about one second to save an edited sound. Load an edited copy and hold `KNOB BANK + FADER BANK` to delete it. Press `ENV` to use `ENV OVR`. For Loudness, hold `FX + SCALE`, press `SCALE` to toggle it, and use `OCT-` / `OCT+` to adjust its amount.

## Drum Kit Lock

Replace one hit in an already recorded Drum pattern with a sound from another kit, while all other recorded hits remain unchanged.

**Access:** Select Drum → open the `KIT` page → set `KIT LOCK` to `ON` → select the kit containing the replacement sound → overwrite only the desired step/hit by recording it again. That hit retains its source-kit sound after returning to the main kit.

## Sequencer and Performance

- Live recording and playback on all five tracks.
- Full 24-sound drum recording and full drum clear.
- Live mute/unmute for all five tracks.
- Seven live FX scenes: Ambient Air, Sunset, Bloom, Neon Cloud, Chrome, Infinite and Wide Tape.

**Access:** Press `SEQ REC` to record and `PLAY` to start playback. Hold `SEQ REC` for full drum clear. Hold `GLOBE` and use the first five white keys for track mute. Hold `GLOBE + FX` to choose a live scene; press `HOME` to cancel it and restore prior FX values.

## Fader, Knob and Pad Assignment

- Two independent fader banks: A and B.
- Each fader can be assigned to Track 1–4 Level, Drum Level, Selected Level, Selected Filter, Selected Reverb, Selected Delay, Selected Pan, Selected Distortion, Selected Chorus or `OFF`.
- Fader pickup prevents value jumps: a fader takes control only once it reaches the stored value.
- Knobs can be assigned to Page Macro, Selected Level, Selected Filter, Selected Reverb, Selected Delay, Selected Pan, Swing, Step and Gate.
- Pads support Drum, Synth and Mix modes.

**Access:** Press `FADER BANK` to switch banks. Hold `PATCH + FADER BANK` to configure faders; use `K2` to select F1–F4, `K5` to choose the assignment, then press `PATCH` to save. Hold `PATCH + KNOB BANK` for Knob/Pad setup. Hold `PATCH + KNOB BANK + FADER BANK` for complete controller setup.

## USB MIDI and DAW Mode

- USB MIDI output for Logic and other DAWs.
- DAW Mode sends keyboard and pads directly to the computer.
- Pitch/Mod wheels and pads transmit MIDI data.
- MIDI Type, Number and Channel can be edited from the hardware.

**Access:** Connect USB, then press `<` and `>` together to enter or leave DAW Mode. In DAW Mode, open `EDIT`, touch the target control and change its MIDI settings.

## Metronome and K1

- Adjustable metronome level with improved maximum volume.
- Turning K1 shows the current Master Volume for two seconds.

**Access:** Open the click/metronome settings and adjust `CLICK`. Turn `K1` to display the Master Volume readout.

## Pad Lights and Startup

- Pad touch lighting: ON/OFF, Cyan, Fuchsia, Purple, Blue, Green, Yellow and White.
- Adjustable pad brightness and flash duration.
- Boot choices: Off, Neon Wave, Rainbow Wave and Color Wave.
- The SPAMPY 37 Testarossa startup image remains on-screen for three seconds.

**Access:** Hold `PATCH` → `PAD` to configure Pad Light, Color, Brightness and Flash. On the second PAD page, configure `BOOT WAVE` and `BOOT COLOR`.

## About and Games

- Custom SPAMPY About screen with correct Elite or Pro hardware identification.
- Neon Orbit, Bubbles, Pang, Neon Blocks and Neon Breaker are included.

**Access:** Hold `PATCH` → `ABOUT` for firmware information. Games use their assigned `PATCH` button combinations.

## Source and Licence

The release includes separate Elite and Pro source archives. The firmware source is based on GPL-3.0-only components; see [LICENSE](LICENSE).
## Disclaimer
> **Disclaimer:** SPAMPY 37 is unofficial firmware. Install and use it at your own risk. Always create a full backup with M-Flasher before updating. SPAMPY is not affiliated with M-VAVE.
