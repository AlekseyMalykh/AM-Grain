# AM Grain 0.4.0

A stereo granular VST2 effect for **Akai MPC Sample running Am MOD**, built for AArch64 Linux. Capture four seconds of input, freeze a texture, scan it at an independent speed or retrigger slices on the beat.

[Инструкция на русском](README.ru.md) · [Am MOD host](https://github.com/AlekseyMalykh/am-mod)

| Stretch | Cloud |
| --- | --- |
| ![Stretch](docs/screens/stretch.png) | ![Cloud](docs/screens/cloud.png) |

These are native 320×218 Sample Screen SDK frames from the ARM64 effect running under QEMU in the Am MOD host fixture. The device adds the surrounding header and control labels. Hardware audio quality and sustained CPU load remain untested.

## New in 0.4.0

![Drift with loop zoom](docs/screens/drift.png)

Bank 6 adds eight presets. Try Halo and Drift for ambient textures, Shards and TapeCut for glitch, Pocket and Roll for drums, Choir and Double for vocals. Enable Sync for beat divisions. Morph moves from manual settings to the preset. Discrete choices switch at 50%. Mix, Freeze, Sync, Quality and region markers stay under manual control. The host knobs retain their manual values. Turn Morph down to hear edits to the other controls.

Hold **Loop** in the Am MOD plugin editor and tap a pad. Pad 1 toggles Freeze, 2 toggles Sync, 3 complements Reverse probability, 4 disables LFO modulation while phase continues and 5 compares manual settings with the preset. Release Loop to return. Flip and LFO Off apply to both sounds.

While frozen, Zoom selects four seconds, the whole capture or the selected loop. The green strip locates the loop inside the capture. Stretch shows direction and speed. With modulation active the white tick marks the base, blue shows the range and amber marks the last launch before randomization and scale snapping.

## Features from 0.3.0

![Freeze region and minor pentatonic Cloud](docs/screens/region.png)

The first five banks retain the 30 controls from 0.3.0. The first 18 retain their indices. The extra controls default to neutral settings.

- **PitRnd** adds up to ±12 semitones per grain. Scale snaps the combined pitch, modulation and random offset to intervals relative to the source within ±12 semitones. Choose chromatic, major, natural minor, major or minor pentatonic, or fifths. Quantization disables Cloud detuning.
- **Spread** adjusts the stereo side signal before Width pans the grain. 0% collapses to mid, 100% preserves the input, 200% doubles side relative to mid. Filter selects a per-grain low-pass or high-pass at 60–18000 Hz. Shape selects Hann, triangle, squared Hann (Soft) or a broad Gate. Contour moves the peak.
- **Start / End** mark the frozen audio from oldest to newest. Green markers bound the loop. Crossing the controls swaps their roles. Minimum length is 20 ms. Position measures age from the right edge. Existing grains finish with their original bounds. Live input retains the full buffer.
- **LFO** is a free-running sine at 0.05–10 Hz. Three depths modulate Position, Pitch and Size on new launches. Size depth follows the logarithmic knob. Delay uses delay time for positioning. Stutter latches a new position per group.
- **Try it** with four seconds of frozen audio, Cloud, Size 180 ms, PitRnd 7 st, MinPent, Spread 125%, Start 20%, End 75%, LFO 0.5 Hz and depths of 30%, 3 st and 15%.

## Changes in 0.2.3

Pitch, Position and Feedback ramp over 30 ms. Pitch and Position are sampled at each launch. Existing grains retain their trajectories and finish their windows across mode changes. Lowering Quality fades surplus voices over 5 ms, so the count can briefly exceed the new cap. High uses four-point cubic interpolation except at capture edges. Normal and Eco keep linear interpolation. All modes interpolate the envelope table.

## Changes in 0.2.2

Grains launched during Freeze can cross either end of the capture with a 3 ms overlap. Long grains can loop several times through a short recording. On release, existing frozen grains finish against the captured audio while new grains use live input. Stutter still caps grain length at its rhythmic interval. All 18 controls and the plugin ID are unchanged.

## Changes in 0.2.1

Sweeping Density with Sync off now preserves the time remaining until the next grain and keeps the Stretch scan moving. With Sync on, smooth host tempo changes preserve the four-trigger Stutter cycle. The VST ID and all 18 parameter indices match 0.2.0.

## Install

1. Back up your work. Keep the previous plugin folder intact. Am MOD checks the relative path and file fingerprints on recall. Version 0.4.0 installs alongside earlier versions with a separate menu entry and the first 18 parameter indices preserved from 0.2.0.
2. Open **AM-Grain-0.4.0-mpc-arm64.zip** and merge the VST2 Plugins folder into the SD root. Keep the other plugins intact. The binary belongs at `VST2 Plugins/Am MOD - VST - AM Grain 0.4.0/VST/am-grain-arm64.so`.
3. Safely eject, restart and open **Am MOD → Mixer → FX → empty slot → AM Grain 0.4.0**. Start an audio source. B3 switches between the plugin screen and the host parameter list. Turn DATA to change banks.

## Plugin screen controls

| Bank | K1 | K2 | K3 |
| --- | --- | --- | --- |
| 1 | Mode | Size | Mix |
| 1 + Shift | Density | Pitch | Spray |
| 2 | Position | Freeze | Reverse |
| 2 + Shift | Width | Feedback | Sync |
| 3 | Speed | Rate | Delay |
| 3 + Shift | Contour | Scatter | Quality |
| 4 | PitRnd | Scale | Spread |
| 4 + Shift | Filter | Cutoff | Shape |
| 5 | Start | End | LFO Hz |
| 5 + Shift | LFO Pos | LFO Pit | LFO Siz |
| 6 | Preset | Morph | Zoom |
| 6 + Shift | Flip | LFO Off | Manual |

The generic parameter list follows VST index order. Freeze waits for 100 ms of history and then stops the writer. Record the output before reloading a project if you want to keep a frozen texture. The audio buffer is temporary.

## Algorithms

- **Classic** starts individual grains around a moving delay offset. Size spans 12–240 ms. Pitch spans ±12 semitones.
- **Stretch** scans independently of pitch from −2× to +2×. Freeze a phrase and try +0.50×, 0× and −1×.
- **Position** pins a small region until you move Position or the live ring overwrites the source. Freeze keeps the point available.
- **Cloud** distributes a slightly detuned group of 2, 4 or 6 grains across the spray field per trigger, depending on quality.
- **Grain Delay** has independent launch and delay divisions. Try 1/16 Rate, 1/8 Delay. Free delay spans 25–3800 ms. Long delays are limited by the available audio.
- **Stutter** relatches a live slice every four triggers or before the captured audio expires. Start with zero Spray and Reverse for clean repeats.

Sync follows host tempo and beat position during playback. Rate includes straight divisions from 1/64 through a whole note and 1/16 and 1/8 triplets. At stop it continues at the last supplied tempo, with 120 BPM as fallback. Free Density spans 2–32 triggers per second.

Contour skews the grain envelope from early to late peak. Scatter selects Random, centre-panned Mono, smooth Warp or cyclic Orbit. Cloud distributes voices within each group. Quality sets a voice budget of 12, 24 or 48. Start at Normal. The waveform shows the input history, white marks the scan centre and amber marks the possible start region. Grain dots encode pan and direction.

## Build and verify

On Linux with GNU Make, Python 3, g++ and aarch64-linux-gnu-g++, run `make package`. The two ZIPs and SHA256SUMS are written to dist. Run `make test` for standalone DSP and screen checks. All DSP storage is preallocated at activation.

Optional host tests require an Am MOD checkout and local device root filesystems. Set AM_HOST_SRC to the host's sd-mod-session/src directory and AM_PROBE to the external-plugin-probe executable. Adjust the QEMU sysroot paths in the scripts for your machine. Run `bash build.sh`, `bash check-sanitized.sh` and `bash verify-final.sh` in order. The suite exercises in-place stereo processing, dry equality, Freeze, rendering, all six modes, PPQ restarts and tempo changes. See [third-party credits](THIRD_PARTY.md).

After packaging, run `bash check-project.sh` with the previous 0.2.0 binary ZIP in dist or set GRAIN_PREVIOUS to its path. This optional test uses the Am MOD checkout and QEMU probe. It saves and restores two slots in separate processes with the mixer and external plugin codecs. Full XPJ recall on hardware is still pending.

The samplemods folder contains an unpublished catalog draft for the Plugins section. Confirm the repository URL before submission.
