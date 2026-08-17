# Aurora Broadcast Processor

[![Windows CI](https://github.com/pheonix666999/Aurora/actions/workflows/ci-windows.yml/badge.svg)](https://github.com/pheonix666999/Aurora/actions/workflows/ci-windows.yml)
[![macOS CI](https://github.com/pheonix666999/Aurora/actions/workflows/ci-macos.yml/badge.svg)](https://github.com/pheonix666999/Aurora/actions/workflows/ci-macos.yml)

Aurora Broadcast Processor is a complete audio-processing chain for digital broadcasting, internet radio, streaming, podcast production, and continuous programme audio. It combines input cleanup, slow automatic gain control, six-band equalization, four-band compression, harmonic enhancement, stereo management, oversampled peak shaping, and final look-ahead limiting in one responsive interface.

Aurora processes audio only. It is not an RF transmitter, FM stereo/RDS generator, broadcast scheduler, encoder, or certified loudness/true-peak compliance meter.

## Contents

- [What Aurora does](#what-aurora-does)
- [Formats and system support](#formats-and-system-support)
- [Installation](#installation)
- [Quick start](#quick-start)
- [Interface map](#interface-map)
- [Complete control reference](#complete-control-reference)
- [Factory presets](#factory-presets)
- [Practical workflows](#practical-workflows)
- [Signal flow and latency](#signal-flow-and-latency)
- [Preset and state storage](#preset-and-state-storage)
- [Building from source](#building-from-source)
- [Troubleshooting](#troubleshooting)
- [Limitations and licensing](#limitations-and-licensing)

## What Aurora does

Aurora runs the signal through this fixed processing order:

```mermaid
flowchart LR
    A[Input trim and cleanup] --> B[Slow gated AGC]
    B --> C[Six-band EQ]
    C --> D[Four-band crossover]
    D --> E[Four linked compressors]
    E --> F[Harmonic enhancer]
    F --> G[Stereo and low-end control]
    G --> H[4x oversampled peak control]
    H --> I[Look-ahead limiter]
    I --> J[Output trim, polarity, and meters]
```

Major features include:

- Mono and stereo audio processing.
- Input sanitization, DC blocking, and a 12 dB/octave high-pass filter.
- Slow RMS automatic gain control with a silence gate and adjustable stereo linking.
- Six interactive EQ bands: low shelf, four bell bands, and high shelf.
- A live 4096-point FFT rendered as an Arduino-style 24-band segmented LED spectrum with peak hold.
- Three Linkwitz-Riley crossover points feeding four compressor bands.
- Stereo-linked, soft-knee compression with per-band timing, makeup, mix, enable, and solo.
- Harmonic density with drive, wet/dry mix, and tone.
- Mid/side stereo width and left/right balance.
- Enabled-by-default low-end preservation that removes unstable low-frequency side content while retaining centered bass.
- Gradual stereo-correlation protection.
- 4x oversampled Soft or Firm peak shaping.
- Fixed-latency look-ahead limiting with Transparent and Punch release behavior.
- Peak/RMS, AGC gain, band gain-reduction, limiter-reduction, correlation, and peak-warning displays.
- Ten factory presets, timestamped user presets, portable preset export, A/B snapshots, and full host state recall.
- A large 1440 x 900 default interface, resizable from 960 x 620 up to 2560 x 1600 pixels.
- A one-click Maximize/Restore Size control that remembers the previous editor dimensions.

## Formats and system support

| Platform | Minimum target | Plug-in formats | Standalone | Architecture |
|---|---|---|---|---|
| Windows | Windows 10/11 | VST3 | Yes | x64 |
| macOS | macOS 11 or newer | VST3 and Audio Unit | Yes | Universal Apple Silicon + Intel |

Aurora accepts matching mono-to-mono or stereo-to-stereo buses. The supported processing rates are 44.1, 48, 88.2, and 96 kHz. The host controls the sample rate and buffer size.

The standalone application uses JUCE's audio-device settings and the same processor and interface as the plug-in. Aurora does not need MIDI input or output.

## Installation

### Windows installer

1. Download the Windows release artifact or release package.
2. Extract the downloaded ZIP if GitHub supplied the installer inside an artifact.
3. Run `AuroraBroadcastProcessor-Setup-vX.Y.Z.exe`.
4. Choose the VST3, standalone application, documentation, and optional shortcuts.
5. Finish installation, then rescan plug-ins in the audio host.

The installer places:

- `Aurora Broadcast Processor.vst3` in `%CommonProgramFiles%\VST3`.
- The standalone application and documentation under `%ProgramFiles%\Ammar Audio Labs\Aurora Broadcast Processor`.
- An uninstaller in Windows Installed Apps.

For a manual installation, copy the **complete** `Aurora Broadcast Processor.vst3` directory to `%CommonProgramFiles%\VST3`. Do not copy only the DLL inside the bundle.

Windows builds are currently unsigned. Windows SmartScreen may therefore display an unknown-publisher warning.

### macOS installation image

1. Download `AuroraBroadcastProcessor-Setup-macOS-Universal-vX.Y.Z.dmg`.
2. Open the DMG.
3. Copy the desired items to the standard folders shown inside the image:
   - `Aurora Broadcast Processor.vst3` to `/Library/Audio/Plug-Ins/VST3` or `~/Library/Audio/Plug-Ins/VST3`.
   - `Aurora Broadcast Processor.component` to `/Library/Audio/Plug-Ins/Components` or `~/Library/Audio/Plug-Ins/Components`.
   - `Aurora Broadcast Processor.app` to `/Applications` or `~/Applications`.
4. Restart or rescan the host.

The macOS bundles are Universal, so the same package supports Apple Silicon and Intel Macs. Current CI bundles are ad-hoc signed but not Apple Developer ID signed or notarized; Gatekeeper may warn until production signing and notarization are configured.

### Uninstallation

- Windows: use **Settings > Apps > Installed apps > Aurora Broadcast Processor**, or run the supplied uninstaller.
- macOS: remove the Aurora `.vst3`, `.component`, and `.app` bundles from the folders listed above.

Normal uninstallation preserves user presets. See [Preset and state storage](#preset-and-state-storage) if those files should also be removed.

Full installation details are available in [docs/INSTALLATION.md](docs/INSTALLATION.md).

## Quick start

1. Insert Aurora on the final programme or stream bus. Avoid placing another uncontrolled gain stage after Aurora.
2. Load **Safe Start** from the preset selector.
3. Play representative programme material, including quiet speech, dense music, bass-heavy material, and transitions.
4. Set **Input Trim** so normal input has healthy headroom and the input meters do not remain near 0 dBFS.
5. Set the **AGC Target** and its maximum gain/attenuation limits. Watch the **AGC gain** meter to make sure silence is not being raised.
6. Shape the tonal balance by dragging the numbered EQ nodes. Make small changes first.
7. Adjust the three crossover points only when the default four frequency regions do not suit the material.
8. Set each compressor **Threshold** while watching the four **Band Thresholds** activity bars. Use moderate reduction instead of constant heavy compression.
9. Add harmonic enhancement with **Enhancer Drive** and **Enhancer Mix**. Level-match before judging it.
10. Set stereo width conservatively. Keep **Low-End Preservation** and **Correlation Protection** enabled unless there is a measured reason not to.
11. Increase **Clipper Drive** and **Limiter Drive** only as much as needed. Watch limiter reduction and Peak Safety.
12. Set the **Limiter Ceiling** and **Output Trim** for the intended downstream encoder or delivery platform.
13. Use **Snapshot A** and **Snapshot B** to compare alternatives at similar perceived loudness.
14. Test through the real streaming codec and on mono, headphones, small speakers, and full-range monitoring before continuous use.

## Interface map

The editor has four functional areas.

### 1. Header and command bar

The top three rows are always visible:

| Control | Location | Function |
|---|---|---|
| Preset selector | Header, second row | Loads one of the ten factory presets. Loading a factory preset resets all parameters to defaults before applying that preset's changes. |
| Previous / Next | Beside the preset selector | Moves backward or forward through the factory-preset list, wrapping at either end. |
| Save | Right side of preset row | Saves the current state as a timestamped `.aurorapreset` in Aurora's user-preset folder. |
| Export... | Right side of preset row | Opens a file chooser and exports the current state as a portable `.aurorapreset` file. |
| Reset Preset | Right side of preset row | Restores the complete **Safe Start** preset. |
| Snapshot A / Snapshot B | Third header row | Recalls either working comparison state. Leaving one side captures its current settings before recalling the other. |
| Copy A to B / Copy B to A | Third header row | Replaces one comparison state with an exact copy of the other. |
| Show Controls / Hide Controls | Top-right | Shows or hides the complete scrollable control area. The main displays remain visible. |
| Maximize / Restore Size | Top-right | Expands the editor to the largest safe size for the current display, up to 2560 x 1600, then restores the previous dimensions. |
| Global Bypass | Top-right | Crossfades to a latency-matched dry path so bypass does not shift the programme in time. |
| About | Top-right | Shows the product purpose and version. |

All sound controls are exposed as host parameters and are saved in the plug-in state. Parameter changes are smoothed where appropriate to reduce clicks.

### 2. Spectrum + Parametric EQ

The large upper-left panel combines an Arduino-style graphic equalizer display with the six numbered parametric-EQ nodes. The FFT is grouped into 24 logarithmic audio bands and drawn as individual LED segments: green for normal energy, amber for the upper range, and red near the top. Cyan markers hold recent peaks briefly so fast transients remain visible.

- Drag a node horizontally to change its frequency.
- Drag a node vertically to change its gain.
- Use the mouse wheel after selecting a node to adjust Q.
- Double-click a node to restore that band's default frequency and gain.
- The green curve is the combined EQ response.
- **Input** mode uses the full segmented display for the incoming signal.
- **Output** mode uses the full segmented display for the processed signal.
- **Input and Output** splits each frequency column: dimmer input LEDs on the left and brighter output LEDs on the right.
- The analyzer uses the first/left input and output channel for visualization. It does not change the sound.

The analyzer display spans approximately 30 Hz to 18 kHz with a -72 to 0 dB scale; the overlaid EQ response and nodes retain their -12 dB to +12 dB adjustment range. The detailed EQ controls below provide exact numeric entry, band enable switches, and master enable.

### 3. Control Strip Activity

The center panel fills the former empty space with a live overview of the controls that most directly shape the sound:

| Tile | What it displays |
|---|---|
| EQ Bands | Current frequency and gain positions for all six EQ bands. Active bands are green; disabled bands are muted. |
| Band Thresholds | Threshold lines for compressor bands B1-B4 plus red, real-time gain reduction. |
| Harmonic Shape | A transfer curve driven by Enhancer Drive, Mix, and Tone, with the current drive and mix shown below. |
| Stereo + Low End | Stereo width, balance position, measured correlation, and the low-end preservation cutoff. A red ellipse indicates negative correlation. |

This panel is a display, not a second set of controls. Edit the values with the EQ surface or the detailed controls below.

### 4. Real-Time Metering

The upper-right panel provides:

- **IN L / IN R:** input levels before processing.
- **OUT L / OUT R:** final output levels.
- Filled bars: RMS level.
- Bright horizontal lines: peak level.
- **AGC gain:** current average gain added or removed by the slow AGC.
- **Limiter reduction:** maximum current limiter gain reduction.
- **Stereo correlation:** approximately +1 for strongly in-phase, 0 for decorrelated, and below 0 for potentially unsafe stereo.
- **Peak safety:** a latched warning for output clipping or excessive level entering the oversampled peak stage.

Click anywhere on the meter panel to clear peak warnings. If the cause remains, the warning will return.

### 5. Detailed controls and footer

Select **Show Controls** to reveal every parameter in labeled, scrollable sections. Knobs can be dragged or edited using their numeric value field. Double-clicking a knob restores its declared default.

The footer reports the current sample rate, host block size, total processing latency in samples, and Aurora version.

Aurora opens at 1440 x 900 on displays that can accommodate it. Use **Maximize** for the largest safe editor area or drag the resize corner/host window edge for a custom size. In a plug-in, the audio host owns the outer operating-system window, so Aurora maximizes its embedded editor rather than taking control of the host itself. The standalone application uses the same Maximize/Restore Size control.

## Complete control reference

### Input and automatic leveling

Location: first section of the detailed-controls area.

| Control | Range / default | What it does and how to use it |
|---|---|---|
| Input Trim | -18 to +18 dB / 0 dB | Adjusts level before every processing stage. Lower it when the source is already close to full scale; raise it only when genuinely needed. |
| Enable DC Blocking | Off/On / On | Removes sub-audible DC offset before further processing. Normally leave enabled. |
| Enable High-Pass Filter | Off/On / On | Enables the input high-pass filter. |
| High-Pass Frequency | 15 to 60 Hz / 25 Hz | Sets the 12 dB/octave high-pass cutoff. Raise it to remove rumble, but avoid thinning wanted bass. |
| Enable Automatic Gain Control | Off/On / On | Enables slow RMS programme leveling before EQ and compression. |
| AGC Target | -24 to -8 dBFS / -15 dBFS | Sets the slow RMS level the AGC tries to approach. A higher value is louder and drives later stages harder. |
| AGC Maximum Gain | 0 to +15 dB / +9 dB | Limits how much the AGC may raise quiet material. Reduce it to avoid lifting noise and ambience. |
| AGC Maximum Attenuation | -15 to 0 dB / -9 dB | Limits how much the AGC may turn loud sources down. |
| AGC Attack | 100 to 2000 ms / 500 ms | Controls how quickly the AGC applies downward correction when programme level rises. Shorter is faster; longer is smoother. |
| AGC Release | 1000 to 12000 ms / 4500 ms | Controls how quickly gain returns when programme level falls. Longer values reduce audible level riding. |
| AGC Gate Threshold | -80 to -30 dBFS / -52 dBFS | Stops the AGC from increasing gain when the detector is below this level. Set it above the system noise floor but below legitimate quiet content. |
| AGC Stereo Link | 0 to 100% / 100% | Blends independent left/right detection with maximum-linked detection. Keep near 100% to preserve stereo balance. |

The AGC uses a slow RMS detector; it is not a LUFS loudness normalizer. The **AGC Gate Threshold** is a silence/noise gate for gain control, not an audio mute.

### Six-band parametric equalizer

Location: second detailed section and the interactive upper-left spectrum.

| Control | Range / default | Function |
|---|---|---|
| Enable Parametric Equalizer | Off/On / On | Bypasses or enables the complete six-band EQ with a smooth transition. |
| Enable EQ Band 1-6 | Off/On / On | Enables an individual band without changing its stored frequency, gain, or Q. |
| EQ Band Gain | -12 to +12 dB / 0 dB | Boosts or cuts the selected area. Start with changes around 0.5-2 dB. |
| EQ Band Q | 0.25 to 6.0 / 0.8 | Sets bell-band bandwidth. Lower Q is broader; higher Q is narrower. |

Band roles and frequency limits:

| Band | Filter type | Frequency range | Default | Typical role |
|---|---|---:|---:|---|
| EQ 1 | Low shelf | 30-250 Hz | 90 Hz | Overall bass weight or bass reduction. |
| EQ 2 | Bell | 80-1000 Hz | 280 Hz | Warmth, boom, and low-mid masking. |
| EQ 3 | Bell | 250-3500 Hz | 1 kHz | Midrange body and intelligibility. |
| EQ 4 | Bell | 1-8 kHz | 3 kHz | Presence, vocal clarity, and harshness. |
| EQ 5 | Bell | 2.5-14 kHz | 7 kHz | Definition, sibilance region, and brightness. |
| EQ 6 | High shelf | 5-18 kHz | 11 kHz | Overall air and top-end softness. |

In the current engine, EQ 1 and EQ 6 use fixed-slope shelf designs. Their Q parameters remain in the state for a consistent six-band parameter layout, but do not change the shelf slope. Q is audible on bell bands EQ 2-EQ 5.

### Multiband crossover

Location: third detailed section.

| Control | Range / default | Function |
|---|---|---|
| Low Crossover | 60-300 Hz / 120 Hz | Boundary between dynamics bands 1 and 2. |
| Mid Crossover | 400-3000 Hz / 1100 Hz | Boundary between dynamics bands 2 and 3. |
| High Crossover | 3-14 kHz / 6 kHz | Boundary between dynamics bands 3 and 4. |
| Multiband Amount | 0-100% / 70% | Global blend between uncompressed and per-band processed gain. Use it to scale the overall compression effect without changing each band's setup. |
| Enable Multiband Dynamics | Off/On / On | Enables or smoothly bypasses four-band compression. |

The resulting ranges are:

- Band 1: below the Low Crossover.
- Band 2: Low to Mid Crossover.
- Band 3: Mid to High Crossover.
- Band 4: above the High Crossover.

Aurora enforces sensible ordering and minimum separation between crossover points. The filters are fourth-order Linkwitz-Riley designs intended to recombine coherently.

### Dynamics bands 1-4

Location: four consecutive detailed sections named **Dynamics Band 1** through **Dynamics Band 4**.

Each band has the same control types:

| Control | Range | Function |
|---|---:|---|
| Threshold | -50 to 0 dB | Level above which that band's compressor begins reducing gain. Lower values cause more frequent compression. |
| Ratio | 1:1 to 10:1 | Strength of compression above threshold. 1:1 performs no compression; higher ratios control the band more firmly. |
| Attack | 0.5 to 250 ms | How quickly gain reduction reacts. Slower settings preserve transients; faster settings control peaks. |
| Release | 20 to 2000 ms | How quickly gain recovers. Too short may pump or distort; too long may hold the band down. |
| Knee | 0 to 18 dB | Width of the soft transition around threshold. Higher values make compression begin more gradually. |
| Makeup Gain | -6 to +12 dB | Gain applied to that band after compression. Use it to restore balance, not merely to make every band louder. |
| Parallel Mix | 0 to 100% | Blends the band's dry and compressed gain. Lower values retain more original dynamics. |
| Enable Dynamics Band | Off/On | Enables compression for that band. The crossover band remains audible when its compressor is disabled. |
| Solo Dynamics Band | Off/On | Auditions that crossover band by itself for diagnosis and tuning. |

Defaults:

| Band | Threshold | Ratio | Attack | Release | Knee | Makeup | Mix |
|---|---:|---:|---:|---:|---:|---:|---:|
| Band 1 | -20 dB | 2.40:1 | 35 ms | 280 ms | 6 dB | 0 dB | 100% |
| Band 2 | -18 dB | 2.00:1 | 20 ms | 220 ms | 6 dB | 0 dB | 100% |
| Band 3 | -17 dB | 1.80:1 | 10 ms | 160 ms | 6 dB | 0 dB | 100% |
| Band 4 | -16 dB | 1.60:1 | 4 ms | 110 ms | 6 dB | 0 dB | 100% |

Compression detection is stereo linked, so a peak on either channel applies the same gain reduction to both and does not pull the stereo image sideways. If several Solo switches are enabled, the lowest-numbered active solo takes priority.

### Harmonics, stereo, and low-end preservation

Location: the section immediately after Dynamics Band 4.

| Control | Range / default | Function |
|---|---|---|
| Enable Harmonic Enhancer | Off/On / On | Enables the controlled `tanh` harmonic-density stage. |
| Enhancer Drive | 0-12 dB / 2 dB | Sets level into the nonlinear shape. More drive produces denser saturation. |
| Enhancer Mix | 0-100% / 12% | Blends the enhanced signal with the clean signal. Use this as the main intensity control. |
| Enhancer Tone | -100 to +100% / 0% | Tilts the signal entering the harmonic shape. Negative is warmer/darker; positive emphasizes brighter detail. |
| Enable Stereo Processing | Off/On / On | Enables width and balance processing. |
| Stereo Width | 0-150% / 108% | Scales the side signal. 0% is mono, 100% retains the original width, and values above 100% widen it. |
| Stereo Balance | -100 to +100% / 0% | Attenuates the opposite side to move the image left or right. |
| Enable Low-End Preservation | Off/On / On | Removes low-frequency side energy while leaving center/mid bass intact. |
| Low-End Preservation Cutoff | 40-250 Hz / 120 Hz | Sets the region below which bass is progressively centered. This is the low-end preservation filter. |
| Enable Correlation Protection | Off/On / On | Gradually reduces unsafe widening when measured stereo correlation becomes poor. |

Low-end preservation is not a bass-cut filter: centered bass remains present. It reduces only low-frequency side information, improving mono compatibility and helping lossy encoders handle bass more reliably.

Stereo controls have no effect on a mono bus. When widening stereo, monitor the correlation value and audition mono compatibility.

### Peak control and output

Location: the penultimate detailed section.

| Control | Range / default | Function |
|---|---|---|
| Enable Oversampled Peak Control | Off/On / On | Enables the 4x oversampled peak-shaping stage. |
| Clipper Drive | 0-9 dB / 1.5 dB | Drives peaks into the shaping curve. Increase slowly; excessive drive can sound dense or distorted. |
| Clipper Style | Soft or Firm / Soft | Selects the saturation curve. Soft is rounder; Firm restrains peaks with a different, tighter curve. |
| Enable Look-Ahead Limiter | Off/On / On | Enables final linked limiting. |
| Limiter Drive | 0-12 dB / 3 dB | Raises level into the limiter. More drive generally means more output density and more gain reduction. |
| Limiter Ceiling | -3 to -0.1 dBFS / -0.8 dBFS | Sets the final sample-peak ceiling. Leave additional margin for lossy codecs and unverified inter-sample peaks. |
| Limiter Lookahead | 1-10 ms / 5 ms | Sets effective anticipation. More lookahead can catch transitions more transparently. |
| Limiter Release | 20-500 ms / 120 ms | Sets gain-recovery time. Shorter sounds more urgent; longer is smoother. |
| Limiter Style | Transparent or Punch / Transparent | Transparent uses the stated release; Punch uses faster recovery for a more forward result. |
| Output Trim | -18 to +6 dB / 0 dB | Applies final gain after the limiter. Raising it can exceed the limiter ceiling, so use positive values cautiously. |
| Invert Left Polarity | Off/On / Off | Multiplies the left channel by -1. Use only for deliberate polarity correction or testing. |
| Invert Right Polarity | Off/On / Off | Multiplies the right channel by -1. |

The oversampled stage reduces peak risk but is not a formally certified true-peak limiter. The limiter ceiling is a sample ceiling. Verify the delivered stream with an appropriate external loudness and true-peak meter when compliance matters.

### Spectrum and display

Location: final detailed section.

| Control | Range / default | Function |
|---|---|---|
| Enable Spectrum Analyzer | Off/On / On | Starts or stops live FFT capture and display. Audio processing is unaffected. |
| Spectrum Source | Input, Output, or Input and Output / Both | Chooses whether the LED columns show input, output, or split input/output levels. |
| Analyzer Smoothing | 0-100% / 65% | Controls visual averaging. Higher values create a steadier trace; this has no audio effect. |
| Freeze Spectrum Display | Off/On / Off | Holds the current trace and stops new analyzer capture until released. |

Disabling or freezing the analyzer can reduce interface-related work, but does not bypass any sound processing.

## Factory presets

Every factory preset first restores the declared safe defaults and then applies a small set of intentional changes.

| Preset | Intended use |
|---|---|
| Safe Start | Conservative processing, moderate multiband action, and a safer output ceiling. Best starting point for a new setup. |
| European Contemporary | Tighter bass, clearer presence, mild widening, and moderately assertive limiting. |
| Clean Digital | Light AGC, restrained multiband processing, minimal harmonics, original stereo width, and transparent limiting. |
| Dance Energy | Stronger low-band control, bass weight, presence, and firmer output processing. |
| Warm Adult Contemporary | Added low-mid warmth, softer high frequencies, warmer harmonic tone, and relaxed limiting. |
| Voice Forward | Less low-mid masking, increased vocal clarity/presence, and a higher low-end preservation cutoff. |
| Bass Controlled | Stronger, slower low-band control intended to reduce bass-driven limiter pumping. |
| Bright Pop | Added presence and air with tighter control of the highest dynamics band. |
| Low Bitrate Stream | Softer high end, narrower stereo, more centered bass, lower peak drive, and additional ceiling margin for codecs. |
| Gentle Leveling | Slower AGC, restrained multiband compression, and light limiting. |

These are engineering starting points, not copies of any station or commercial processor. Always tune with legally supplied reference material and the real downstream codec.

## A/B comparison workflow

1. Select **Snapshot A** and create the first version.
2. Select **Snapshot B**. Aurora captures the current A settings and recalls B.
3. Adjust B to create the alternative.
4. Switch between A and B. The side being left is captured automatically before the other side is recalled.
5. Use **Copy A to B** or **Copy B to A** when both sides should begin from one known version.

Compare at similar perceived loudness. A louder setting can appear better even when its tone or dynamics are worse.

Loading a factory preset resets both A and B to that preset.

## Practical workflows

### Stable internet-radio chain

- Begin with **Safe Start**.
- Keep the AGC slow and limit maximum upward gain so quiet transitions do not reveal noise.
- Use the multiband compressors to control spectral imbalance before asking the limiter to do heavy work.
- Keep low-end preservation enabled around 100-150 Hz.
- Use conservative width and watch correlation.
- Set the limiter ceiling with margin appropriate for the destination codec.
- Monitor the encoded output, not only the unencoded plug-in output.

### Speech and voice clarity

- Try **Voice Forward**.
- Use the high-pass filter only as high as necessary for rumble removal.
- Reduce excessive 150-500 Hz energy with EQ 2.
- Add moderate 1-4 kHz presence with EQ 3 or EQ 4.
- Avoid excessive high-band compression, which can make sibilance pump.
- Keep enhancer mix low and judge consonants carefully.

### Bass-heavy music

- Try **Bass Controlled** or **Dance Energy**.
- Solo Dynamics Band 1 temporarily to hear what is driving low-band compression.
- Prefer slower low-band attack/release than high-band timing.
- Reduce low-band makeup or EQ boost before increasing final limiting.
- Keep low-end preservation enabled to prevent wide bass from damaging mono compatibility.

### Codec-conscious output

- Start with **Low Bitrate Stream**.
- Avoid excessive high-frequency boost and stereo width.
- Keep bass centered below an appropriate cutoff.
- Use peak shaping gently and leave extra limiter-ceiling headroom.
- Test the exact bitrate, codec, and streaming platform used for delivery.

## Signal flow and latency

Aurora's processing order is fixed:

1. Non-finite and pathological sample sanitization.
2. Input Trim.
3. DC blocker.
4. High-pass filter.
5. Gated slow RMS AGC.
6. Six-band parametric EQ.
7. Four-band Linkwitz-Riley crossover.
8. Four stereo-linked soft-knee compressors and recombination.
9. Harmonic enhancer and post-shaper DC removal.
10. Mid/side width, balance, low-end preservation, and correlation guard.
11. 4x oversampled peak shaping.
12. Fixed-delay look-ahead limiter.
13. Output Trim and polarity.
14. Output metering and spectrum capture.

Aurora reports the combined oversampling latency plus a fixed maximum 10 ms limiter delay to the host. Changing Limiter Lookahead changes effective detector anticipation from 1-10 ms without changing the reported delay. Global Bypass uses an equal-latency dry buffer and a smooth crossfade.

The current processing latency is shown in samples in the interface footer. Hosts that support plug-in delay compensation should align Aurora automatically.

## Preset and state storage

### Host projects

The plug-in stores all parameters, both A/B snapshots, the selected snapshot, factory-preset reference, analyzer preferences, detailed-control visibility, and editor dimensions in its versioned host state. Reopening a correctly saved host project should restore the complete setup.

### Save and Export

- **Save** creates a file named like `User 20260723-153000.aurorapreset` in the internal user-preset folder.
- **Export...** writes a portable `.aurorapreset` to a location selected by the user.
- Factory presets are embedded in the application and cannot be overwritten.

Current user-preset locations:

- Windows: `%APPDATA%\Ammar Audio Labs\Aurora Broadcast Processor\Presets`
- macOS: `~/Library/Application Support/Ammar Audio Labs/Aurora Broadcast Processor/Presets`

The current interface exposes factory-preset selection, timestamped Save, and portable Export. The engine contains validated user-preset load/import/rename/delete support, but those management commands are not yet exposed as buttons in this version.

## Building from source

### Windows

Install the prerequisites in [docs/INSTALL_PREREQUISITES.md](docs/INSTALL_PREREQUISITES.md), then open an x64 Native Tools PowerShell:

```powershell
./scripts/configure.ps1
./scripts/build-release.ps1
./scripts/run-tests.ps1
```

### macOS

With Xcode and the documented dependencies installed:

```bash
./scripts/github-configure-macos.sh
./scripts/github-build-macos.sh
./scripts/github-test-macos.sh
```

The project uses CMake 3.22 or newer and fetches JUCE 8.0.14 at pinned commit `2cdfca8feb300fb424002ba2c2751569e5bacb64`.

### GitHub Actions installers

- **Windows CI** builds and tests Windows VST3 and standalone targets.
- **macOS CI** builds and tests Universal VST3, AU, and standalone targets.
- **Build Cross-Platform Release** creates the Windows setup EXE, macOS DMG, manual ZIP packages, checksums, manifests, and test-result archives.
- **Publish GitHub Release** publishes verified outputs from a successful release build.

Release artifact names and contents are documented in [docs/ARTIFACTS.md](docs/ARTIFACTS.md). Developer build details are in [docs/BUILDING.md](docs/BUILDING.md) and [docs/GITHUB_ACTIONS.md](docs/GITHUB_ACTIONS.md).

## Troubleshooting

### The plug-in does not appear in the host

- Confirm the host is 64-bit.
- Confirm the complete VST3 bundle is in the standard VST3 folder.
- On macOS AU hosts, confirm the `.component` is in a Components folder.
- Clear the host's plug-in blacklist if a previous scan failed, then rescan.
- Restart the host after installing or replacing a plug-in bundle.

### The standalone application has no audio

- Open its audio-device settings.
- Select valid input and output devices.
- Enable the required input and output channels.
- Choose a sample rate supported by both devices.
- Increase buffer size if audio breaks up.
- Avoid routing the processed output directly back into the live input, which creates feedback.

### The result is pumping or unnaturally dense

- Lower AGC Maximum Gain or lower the AGC Target.
- Raise compressor thresholds or reduce Multiband Amount.
- Lengthen release times, especially in low bands.
- Reduce Clipper Drive and Limiter Drive.
- Check that positive Output Trim is not defeating the limiter ceiling.

### Quiet sections become noisy

- Raise the AGC Gate Threshold above the noise floor.
- Reduce AGC Maximum Gain.
- Remove noise upstream instead of relying on the limiter or multiband stage.

### Bass becomes thin

- Lower the high-pass frequency.
- Reduce cuts in EQ 1 or EQ 2.
- Reduce Dynamics Band 1 compression or negative makeup.
- Low-End Preservation should not remove centered bass; if the bass is mostly stereo side content, lower its cutoff and verify the source in mono.

### Stereo sounds unstable or disappears in mono

- Reduce Stereo Width toward 100%.
- Enable Correlation Protection.
- Enable Low-End Preservation and raise its cutoff cautiously.
- Watch the correlation meter; persistent negative values require attention.

### Peak Safety shows a warning

- Lower Input Trim, Clipper Drive, Limiter Drive, or Output Trim as appropriate.
- Check the limiter is enabled and its ceiling is sensible.
- Click the meter panel to clear the latched warning, then confirm it does not return.

### The spectrum is frozen or missing

- Enable Spectrum Analyzer.
- Disable Freeze Spectrum Display.
- Select the required Spectrum Source.
- The analyzer needs active audio and an open editor to update.

### Windows or macOS blocks the installer

The current Windows artifacts are unsigned, and macOS artifacts are ad-hoc signed but not notarized. Verify the SHA-256 checksum against the release checksum file and install only a trusted repository release. Production distribution requires a Windows code-signing certificate and an Apple Developer ID/notarization workflow.

## Frequently asked questions

### Is there a threshold control?

Yes. Each of the four dynamics bands has its own compressor **Threshold** from -50 to 0 dB. The Control Strip Activity display shows all four threshold positions and their live gain reduction. Aurora also has an **AGC Gate Threshold** for preventing silence/noise from being raised and a **Limiter Ceiling** for final output level; those perform different jobs.

### Does Aurora preserve the low end?

Yes. **Enable Low-End Preservation** is on by default at 120 Hz. It retains centered bass while removing low-frequency side content below the cutoff. It is visible in both the detailed Harmonics/Stereo section and the **Stereo + Low End** activity tile.

### Is it an installer application?

Yes. Windows releases include a normal setup wizard named `AuroraBroadcastProcessor-Setup-vX.Y.Z.exe`, with optional shortcuts and an uninstaller. macOS releases include a Universal installation DMG named `AuroraBroadcastProcessor-Setup-macOS-Universal-vX.Y.Z.dmg`.

### Can Aurora guarantee a legal broadcast loudness or true-peak target?

No. Aurora supplies processing controls, sample-peak limiting, and useful meters, but it is not a certified loudness or true-peak compliance system. Use calibrated external measurement appropriate to the country, platform, and delivery specification.

## Limitations and licensing

- Host compatibility depends on the exact host, operating system, architecture, and plug-in format. Perform host-specific qualification before production use.
- VST2 and WinAmp DSP formats are not included.
- Aurora does not encode streams or generate RF, FM stereo, or RDS signals.
- The analyzer is a visual aid, not a calibrated compliance meter.
- Oversampled peak control reduces peak risk but has not received formal true-peak certification.
- Factory presets still require programme-, station-, and codec-specific listening tests.
- Windows artifacts are unsigned.
- macOS artifacts are ad-hoc signed and not notarized.
- The placeholder website and support email in the source must be replaced before a public commercial release.
- JUCE 8 is dual-licensed under the JUCE licence and AGPLv3. The owner must select and comply with an applicable licence before distributing binaries.

Read [docs/KNOWN_LIMITATIONS.md](docs/KNOWN_LIMITATIONS.md), [LICENSE_NOTICE.md](LICENSE_NOTICE.md), and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) before distribution.

## Additional technical documentation

- [Architecture](docs/ARCHITECTURE.md)
- [DSP design](docs/DSP_DESIGN.md)
- [Complete parameter contract](docs/PARAMETERS.md)
- [Presets](docs/PRESETS.md)
- [Installation](docs/INSTALLATION.md)
- [Build instructions](docs/BUILDING.md)
- [Release artifacts](docs/ARTIFACTS.md)
- [Release process](docs/RELEASE_PROCESS.md)
- [Host testing checklist](docs/HOST_TESTING.md)
- [Performance validation](docs/PERFORMANCE.md)
- [Known limitations](docs/KNOWN_LIMITATIONS.md)
