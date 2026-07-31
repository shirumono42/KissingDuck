# KissingDuck

[English](README.md)

KissingDuckは、描いた音量カーブをRepeat、外部サイドチェイン、MIDI、
または処理対象自身の音声で再生する、Windows x64向けオープンソースVST3です。
Cubase 13を最初の検証対象としています。

![Bezierハンドルとカーブプリセットを備えたKissingDuckの編集画面](docs/screenshots/editor-ui-bezier-presets.png)

> 現在は0.1.0開発版です。制作プロジェクトへ導入する前にバックアップを取り、
> 下記の既知の制限を確認してください。

## 実装済み

- モノ／ステレオのMain入出力と、モノ／ステレオの補助Sidechain入力
- DAW拍位置へ同期するRepeat、サンプル位置を保持するMIDI Note On
- Threshold、Hysteresis、Hold-offを備えたSidechain／Input検出
- ノード追加・移動・削除、1/16 Snap、区間ごとの2次Bezierハンドル、Undo／Redo対応のGain Envelope
- 実際のカーブを描いたサムネイルから選べる4種類の内蔵カーブプリセット
- Amount、Length、Smooth、0–100 msのStart Offset
- トリガー入力、処理後出力、閾値、発火位置のリアルタイム表示
- バージョン付きのカーブ／パラメータ保存と復元
- オーディオスレッド外で記録する日英併記の診断ログ

## Cubaseで使う

1. Release ZIP内の `KissingDuck.vst3` フォルダーを
   `%LOCALAPPDATA%\Programs\Common\VST3\` または
   `C:\Program Files\Common Files\VST3\` へコピーします。
2. Cubaseを再起動し、処理したいトラックのInsertへKissingDuckを追加します。
3. プラグインのサイドチェインボタンを有効にします。
4. キック等の送信元トラックでSendを追加し、KissingDuckのSidechainを選びます。
5. KissingDuckのTriggerを `SIDECHAIN` に切り替えます。
6. 波形と発火マーカーを見ながらThreshold、Hysteresis、Hold-offを調整します。

未接続の場合は画面右上に `Sidechain not connected` と表示されます。
MIDIモードでは、CubaseからプラグインへNote Onをルーティングしてください。

## エンベロープ操作

- 空白をダブルクリック: ノード追加
- ノードをドラッグ: 移動（通常は1/16へSnap、Shiftで一時解除）
- 青い中間ハンドルをドラッグ: 対応する区間のBezier曲線を時間・ゲイン方向へ調整
- マウスホイール: 選択した区間ハンドルのゲインを微調整
- 右クリックまたはDelete／Backspace: 内部ノード削除
- Ctrl+Z／Ctrl+Y（Ctrl+Shift+Z）: Undo／Redo
- 下部の `PUMP`／`TIGHT`／`SWELL`／`GATE` カード: サムネイルを見てカーブを選択

Start Offsetはエンベロープ開始を後ろへずらす機能です。先読みではなく、
プラグインレイテンシーは0 samplesです。負方向のLookaheadは未実装です。

青い中間ハンドルは各ノード間の区間に1つあります。新しいノードを追加すると、
左右の区間にもハンドルが用意されるため、点を増やすだけでは作れない滑らかな
曲線を細かく作れます。プリセットを選ぶと現在のカーブ全体を置き換えます。

## 診断ログ

`%LOCALAPPDATA%\KissingDuck\Logs\KissingDuck.log`

起動、サイドチェイン接続変更、MIDI待ち行列超過、状態復元エラーを、
利用者が読める日英メッセージで記録します。音声処理中のファイル書き込みは行いません。

## ソースからビルド

必要環境:

- Windows 11 x64
- Visual Studio 2022 Community以上（Desktop development with C++）
- CMake 3.20以上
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

`bootstrap.ps1`はVST3 SDK `v3.8.0_build_66` の固定commitとMITライセンスを
検証します。既存の不明なSDKディレクトリは上書きしません。

主な出力:

- `build/out/KissingDuck.vst3`
- `build/out/KissingDuck.exe`
- `build/package/KissingDuck-0.1.0-win64.zip`

## 検証

- DSP／Trigger／可視化の単体テスト
- Steinberg VST3 Validator（47 tests、SideChain Arrangementを含む）
- Debug／ReleaseのVST3とStandaloneビルド
- Standaloneを実起動したUI操作・画面キャプチャ
- Cubase 13でのプラグイン読込、Sidechain表示、音声ルーティング

詳細と未実施項目は[検証記録](docs/verification.ja.md)を参照してください。

## 既知の制限

- Windows x64／VST3のみ
- Lookahead、Trigger Filter／Audition、MIDI Note Range／Velocity Scalingは未実装
- マルチバンド、Trace、グループ同期は未実装
- コード署名とインストーラーは未提供
- 0.1.xでは状態形式が変更される可能性があります

## ライセンスと独立性

KissingDuck独自コードは[MIT License](LICENSE)です。iPlug2、Roboto、VST3 SDK等には
各ライセンスが適用されます。[第三者ライセンス一覧](THIRD_PARTY_NOTICES.md)と
`licenses/`を参照してください。

KissingDuckは独立したクリーン実装で、Devious MachinesおよびDuck/Duck 2とは
無関係です。同製品のコード、画像、プリセット、マニュアル文章、バイナリは使用しません。
VSTはSteinberg Media Technologies GmbHの商標です。

名称について一般Web、音響プラグイン、GitHubの同名候補を確認しましたが、
これは商標クリアランスや法律意見ではありません。商用製品化や商標登録の前には、
対象国・区分について専門家と公式商標データベースで再確認してください。
