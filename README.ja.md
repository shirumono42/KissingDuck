# KissingDuck

[English README](README.md)

KissingDuckは、Windows版Cubaseでの使用を最初の対象とする、オープンソースの
エンベロープ型ダッキングプラグインです。現在は開発中であり、まだ制作環境へ
導入できる段階ではありません。

MVPで実装する機能:

- 64-bit VST3と、UIを実際に起動確認するためのStandaloneアプリ
- 外部サイドチェイン、MIDI、Input、DAW同期Repeatトリガー
- Amount、Length、Smooth、Timingを備えた編集可能なGain Envelope
- Threshold、Hysteresis、Hold-offと、状態が分かるトリガー表示
- サイドチェイン信号と処理結果の可視化
- オーディオスレッドを止めず、利用者にも理解できる診断ログ

## 現在の状態

再現可能なプロジェクト基盤を整備中です。DSP、トリガー、UIなどを機能別
ブランチで開発し、個別テスト後に統合します。

![Standalone基盤画面](docs/screenshots/foundation-ui.png)

## 必要環境

- Windows 11 x64
- Visual Studio 2022（C++によるデスクトップ開発）
- CMake 3.14以降
- submoduleに対応したGit

## 構成とビルド

```powershell
git submodule update --init --recursive
./scripts/bootstrap.ps1
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target KissingDuck-vst3 KissingDuck-app
```

`bootstrap.ps1`は、スクリプト内に記録したMIT版VST3 SDKの固定revisionを取得します。
既存SDKディレクトリを自動で上書きすることはありません。

## ライセンス

本プロジェクトが独自に作成したソースコードは[MIT License](LICENSE)です。
依存物にはそれぞれのライセンスが適用されます。詳細は
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)を参照してください。

VSTはSteinberg Media Technologies GmbHの商標です。本プロジェクトは
Devious Machinesとは無関係であり、Duck/Duck 2のコード、画像、プリセット、
製品アセットを使用しません。
