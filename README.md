# SideContour

日本語版は [README.ja.md](README.ja.md) を参照してください。

SideContour is an open-source, envelope-based ducking plug-in designed first
for Cubase on Windows. The project is under active development and is not yet
ready for production sessions.

Planned MVP:

- 64-bit VST3 and a standalone visual test application
- external side-chain, MIDI, input, and host-synchronised repeat triggers
- editable gain envelope with amount, length, smoothing, and timing controls
- trigger threshold, hysteresis, hold-off, and an understandable status display
- side-chain and output visualisation
- user-facing diagnostics that avoid logging from the real-time audio thread

## Build status

The repository currently contains the reproducible project foundation. Audio
processing and UI are developed on separate feature branches and merged only
after focused tests.

![Standalone foundation UI](docs/screenshots/foundation-ui.png)

## Prerequisites

- Windows 11 x64
- Visual Studio 2022 with Desktop development with C++
- CMake 3.14 or newer
- Git with submodule support

## Configure

```powershell
git submodule update --init --recursive
./scripts/bootstrap.ps1
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target SideContour-vst3 SideContour-app
```

`bootstrap.ps1` fetches the exact MIT-licensed VST3 SDK revision documented in
the script. It refuses to replace an existing SDK directory automatically.

## License

Project-owned source code is licensed under the [MIT License](LICENSE).
Third-party components retain their own licenses; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

VST is a trademark of Steinberg Media Technologies GmbH. This project is not
affiliated with Devious Machines and contains no Duck/Duck 2 code, artwork,
presets, or product assets.
