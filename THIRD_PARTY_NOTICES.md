# Third-party notices / 依存物のライセンス

This file records dependencies shipped, referenced, or used to build the
project. A release audit must verify the exact revision and include every
required copyright notice in source and binary distributions.

このファイルは、参照・ビルド・配布に使用する依存物を記録します。リリース時は
固定したrevisionを再確認し、必要な著作権表示をソース配布物とバイナリ配布物へ
収録します。

## iPlug2

- Source: <https://github.com/iPlug2/iPlug2>
- Pinned revision: `b64192fe18afd9bc9a1fe324db5aceb48f4a0eee`
- License: zlib-like license
- Local license text: `external/iPlug2/LICENSE.txt`

iPlug2 is retained as a Git submodule so its original history, ownership, and
license remain clearly separated from project-owned code.

## Roboto Regular

- Source in pinned iPlug2 tree: `Examples/IPlugEffect/resources/fonts/Roboto-Regular.ttf`
- Upstream family: <https://github.com/googlefonts/roboto-2-classic>
- License: Apache License 2.0

The font is bundled only for stable cross-machine UI rendering. Its license and
copyright notice must be retained in binary release notices.

## Steinberg VST 3 Plug-in SDK

- Source: <https://github.com/steinbergmedia/vst3sdk>
- Pinned tag: `v3.8.0_build_66`
- Pinned repository commit: `9fad9770f2ae8542ab1a548a68c1ad1ac690abe0`
- License: MIT

The VST3 SDK used by iPlug2 is fetched by `scripts/bootstrap.ps1`. The script
also verifies the repository commit and the presence of the MIT license.
Older VST3 licensing terms are not accepted for this project.

## Product and trademark separation

KissingDuck is an independent clean implementation. Devious Machines Duck and
Duck 2 are research references only. Their name, logo, user interface assets,
manual text, presets, curves, binaries, and internal code are not dependencies
and must not be copied into this repository.
