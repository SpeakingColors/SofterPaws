<p align="center"><img src="packaging/icon/softerpaws-256.png" width="120" alt="Softer Paws logo"></p>

# Softer Paws

Free and open source resonance suppressor for Linux, Windows and macOS (VST3 and standalone app) by Studio 87. It finds harsh, ringing frequencies while the music plays and turns them down only while they ring, so the sound gets softer and smoother without losing its character. No AI.

<p align="center"><img src="docs/screenshot.png" width="900" alt="Softer Paws window"><br><sub>The real plugin window.</sub></p>

**[Download the latest release](https://github.com/SpeakingColors/SofterPaws/releases)** (test builds: measured, not yet tried in many DAWs). [Manual (PDF)](docs/SofterPaws-manual.pdf)

## What it does

- Finds and calms resonances across 20 Hz to 20 kHz, with Soft (adaptive) and Hard (fixed threshold) modes.
- Steady keeps the cuts still, so a melody does not go up and down.
- Depth, Detail, Attack, Release and Max cut, plus Tilt of detail, attack and release across the spectrum.
- Up to 8 sensitivity nodes (Bell, Low shelf, High shelf, Low cut, High cut, Band pass, Notch, Tilt) to steer where it works.
- Built-in de-esser for S, T and SH sounds.
- Auto gain keeps the processed sound as loud as the input, so you judge tone, not level.
- Delta (hear only what is removed), Mix, stereo Linked, Unlinked or Mid/Side, external key (sidechain) input with Gain, Low cut, High cut and Listen to key, so a kick can duck a bass or a vocal can make room in a lead.
- Big live display: spectrum with the cuts, waterfall, heat map, and labels with note, frequency, cut and Q of the strongest resonances.

## Install
One zip for all systems. Linux: open the `linux` folder and double click `SofterPaws-Setup`. Windows: run the `.exe`. macOS: open the `.pkg`. Details, removing and the "unknown publisher" warning: `INSTALL.txt`. Works offline.

## Build
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build` (JUCE is fetched by CMake). Playable mockup with the same engine: `docs/mockup/index.html`. `engine_test` checks that the plugin and the mockup sound the same.

## Privacy and licence
No telemetry, no network, no data collected. AGPL-3.0-or-later; the logo is not included, see LOGO.txt. Fonts: Barlow Condensed and JetBrains Mono (OFL).

This repository does not take issues or pull requests. You are welcome to fork it; forks are maintained by their owners. Support: https://ko-fi.com/studio87
