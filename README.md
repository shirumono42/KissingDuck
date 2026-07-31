# KissingDuck

[日本語](README.ja.md)

KissingDuck is an open-source Windows x64 VST3 that plays a user-drawn gain
envelope from host-synced Repeat, external side-chain audio, MIDI, or the
processed track's own input. Cubase 13 is the initial validation target.

![KissingDuck editor with Bezier handles and curve presets](docs/screenshots/editor-ui-bezier-presets.png)

> Version 0.1.0 is a development build. Back up production projects and read
> the known limitations before using it in a session.

## Implemented

- mono/stereo main I/O plus a mono/stereo auxiliary `Sidechain` input
- host-position Repeat and sample-offset MIDI Note On triggering
- side-chain/input detection with threshold, hysteresis, and hold-off
- gain-envelope nodes with add/move/delete, 1/16 snap, per-segment quadratic Bezier handles, undo, and redo
- four built-in curve presets selectable from thumbnails that draw their actual shapes
- amount, musical length, smoothing, and a 0–100 ms Start Offset
- live trigger-input, processed-output, threshold, and trigger-marker overlay
- versioned envelope/parameter state persistence
- bilingual, user-readable diagnostics written outside the audio thread

## Use in Cubase

1. Copy the release ZIP's `KissingDuck.vst3` directory to
   `%LOCALAPPDATA%\Programs\Common\VST3\` or
   `C:\Program Files\Common Files\VST3\`.
2. Restart Cubase and insert KissingDuck on the track to be ducked.
3. Enable the plug-in's side-chain button.
4. Add a Send from the trigger track and choose KissingDuck's Sidechain.
5. Select `SIDECHAIN` as KissingDuck's trigger.
6. Adjust threshold, hysteresis, and hold-off while watching the scope.

The editor reports `Sidechain not connected` when the auxiliary bus is not
routed. For MIDI mode, route Note On events from Cubase to the plug-in.

## Envelope controls

- double-click empty space: add a node
- drag a node: move it (1/16 snap; hold Shift to bypass snap)
- drag a blue midpoint handle: adjust its Bezier segment horizontally and vertically
- mouse wheel: make a small vertical adjustment to the selected segment handle
- right-click or Delete/Backspace: remove an interior node
- Ctrl+Z / Ctrl+Y (Ctrl+Shift+Z): undo / redo
- click a `PUMP`, `TIGHT`, `SWELL`, or `GATE` card: select its pictured curve

Start Offset delays the envelope start. It is not lookahead; reported plug-in
latency remains 0 samples. Negative/lookahead timing is not implemented.

Every interval between nodes has one blue midpoint handle. Adding a node gives
both adjacent intervals their own handles, so you can create smooth local
curves rather than only adding straight-line breakpoints. Selecting a preset
replaces the current complete curve.

## Diagnostic log

`%LOCALAPPDATA%\KissingDuck\Logs\KissingDuck.log`

The log records startup, side-chain connection changes, MIDI queue overflow,
and invalid state restoration in readable English and Japanese. It never
writes files from the audio callback.

## Build from source

Requirements:

- Windows 11 x64
- Visual Studio 2022 with Desktop development with C++
- CMake 3.20 or newer
- Git

```powershell
git clone --recurse-submodules https://github.com/shirumono42/KissingDuck.git
cd KissingDuck
./scripts/bootstrap.ps1
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target KissingDuck-vst3 KissingDuck-app
ctest --test-dir build -C Release --output-on-failure
./scripts/package.ps1
```

`bootstrap.ps1` verifies the pinned VST3 SDK `v3.8.0_build_66` commit and
its MIT license. It refuses to overwrite an unknown existing SDK directory.

Outputs:

- `build/out/KissingDuck.vst3`
- `build/out/KissingDuck.exe`
- `build/package/KissingDuck-0.1.0-win64.zip`

## Verification

- DSP, trigger, and visualization unit tests
- Steinberg VST3 Validator (47 tests, including SideChain Arrangement)
- Debug and Release VST3/standalone builds
- real standalone launch, interaction, and screenshot inspection
- Cubase 13 plug-in loading, side-chain exposure, and routed audio

See the [verification record](docs/verification.md) for evidence and remaining
manual checks.

## Known limitations

- Windows x64 and VST3 only
- no lookahead, trigger filter/audition, MIDI note range, or velocity scaling
- no multiband processing, trace, or group synchronization
- no code signing or installer
- the state format may change during the 0.1.x development series

## License and independence

Project-owned code is under the [MIT License](LICENSE). iPlug2, Roboto, and the
VST3 SDK retain their own licenses; see [third-party notices](THIRD_PARTY_NOTICES.md)
and `licenses/`.

KissingDuck is an independent clean implementation and is not affiliated with
Devious Machines or Duck/Duck 2. It uses none of their code, artwork, presets,
manual text, or binaries. VST is a trademark of Steinberg Media Technologies GmbH.

General web, audio-plug-in, and GitHub searches found no exact-name software
conflict at review time. This is not trademark clearance or legal advice.
Before commercial release or registration, search official trademark databases
for every target jurisdiction and class and obtain professional advice.
