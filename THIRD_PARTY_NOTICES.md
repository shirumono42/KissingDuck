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
- Included license text: `licenses/iPlug2-LICENSE.txt`

iPlug2 is retained as a Git submodule so its original history, ownership, and
license remain clearly separated from project-owned code.

## Roboto Regular

- Source in pinned iPlug2 tree: `Examples/IPlugEffect/resources/fonts/Roboto-Regular.ttf`
- iPlug2 introduction commit: `e2c5f9a3b91238cc2e25ae0fadfb7ffc8ea99a93` (2018-05-29)
- Font metadata: `Version 1.100141; 2013`, `Font data copyright Google 2012`
- SHA-256: `b2efabca5ea4bc56eea829713706b5cd0788b82aca153bd4adde9b1573933b4f`
- Official archived family source/license: <https://github.com/googlefonts/roboto-2>
- License: Apache License 2.0

The font is bundled only for stable cross-machine UI rendering. The complete
Apache 2.0 text is included at `licenses/Roboto-APACHE-2.0.txt` and in every
binary package.

## Steinberg VST 3 Plug-in SDK

- Source: <https://github.com/steinbergmedia/vst3sdk>
- Pinned tag: `v3.8.0_build_66`
- Pinned repository commit: `9fad9770f2ae8542ab1a548a68c1ad1ac690abe0`
- License: MIT
- Included license text: `licenses/VST3-SDK-LICENSE.txt`

The VST3 SDK used by iPlug2 is fetched by `scripts/bootstrap.ps1`. The script
also verifies the repository commit and the presence of the MIT license.
Older VST3 licensing terms are not accepted for this project.

## Linked iPlug2 components

The selected NanoVG graphics and iPlug2 runtime paths also compile portions of
Cockos WDL and NanoVG/NanoSVG under permissive zlib-style licenses. The
standalone QA target additionally compiles RtAudio and RtMidi. Their notices
are retained in the pinned iPlug2 source tree and summarized by the included
iPlug2 license.

Windows standalone audio can compile ASIO-related support. Because the ASIO
redistribution terms require a separate review, KissingDuck's public 0.1.0
binary package contains the VST3 bundle only. `KissingDuck.exe` is a local
visual/audio QA target and must not be attached to a release until that audit
is complete.

## Release audit result / 配布監査結果

- Project code: MIT — source and binary redistribution allowed with notice.
- VST3 SDK 3.8.0 pinned source: MIT — notice included.
- iPlug2 and selected graphics/runtime code: permissive licenses — notice included.
- Roboto Regular: Apache 2.0 — full license included.
- Standalone/ASIO: excluded from the public package pending a separate audit.

プロジェクト独自コード、MIT版VST3 SDK、iPlug2、Robotoの必要表示を配布ZIPへ
同梱します。ASIO関連条件を追加確認するまでStandalone実行ファイルは配布しません。

## Product and trademark separation

KissingDuck is an independent clean implementation. Devious Machines Duck and
Duck 2 are research references only. Their name, logo, user interface assets,
manual text, presets, curves, binaries, and internal code are not dependencies
and must not be copied into this repository.
