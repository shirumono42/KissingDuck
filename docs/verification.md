# Verification record

Last updated: 2026-07-20

## Completed

- Debug and Release builds on Windows 11 x64 with Visual Studio 2022 and Windows SDK 10.0.26100
- five automated test groups covering DSP, audio triggering, the fixed-size
  scope, time-signature-aware timing, and sidechain-to-gain integration
- real standalone launch, node selection, tension editing, and visual screenshot review
- VST3 auxiliary input explicitly named `Sidechain`
- Steinberg VST3 Validator: 47 passed / 0 failed
  - SideChain Arrangement
  - bus activation and consistency
  - mono/stereo
  - 32-bit and 64-bit sample processing
  - variable block sizes
  - 22.05–384 kHz plus unusual sample rates
  - state transitions and bypass persistence
- bilingual diagnostic log generated and inspected after a real launch
- VST3-only release ZIP, third-party license payload, and SHA-256 file inspected

## Deferred on this machine

- Cubase 13 is installed and was started, but the user deferred interaction
  beyond its safe-mode dialog
- insertion, side-chain button, Send routing, and audio triggering inside Cubase
- MIDI routing, tempo track, mid-song start, loop, and offline export
- project save/reload
- first GitHub Actions run after repository publication

Do not describe the build as a Cubase-validated release until these checks pass.

## Manual Cubase checklist

1. Insert KissingDuck on a bass track.
2. Enable its side-chain and route a kick Send.
3. Open the editor and confirm `Sidechain connected`.
4. Confirm the kick trace and trigger markers in the scope.
5. Exercise threshold boundaries, hysteresis, and hold-off.
6. Place MIDI Note On events inside processing blocks and compare recorded timing.
7. Test 44.1/48/96 kHz and several buffer sizes.
8. Compare tempo changes, mid-song start, locator loop, and offline export.
9. Edit the curve, save, restart, and confirm exact restoration.
10. Inspect `%LOCALAPPDATA%\KissingDuck\Logs\KissingDuck.log`.
