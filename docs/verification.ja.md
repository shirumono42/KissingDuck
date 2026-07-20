# 検証記録

最終更新: 2026-07-20

## 完了

- Windows 11 x64、Visual Studio 2022、Windows SDK 10.0.26100でDebug／Releaseビルド
- DSP、音声Trigger、固定長Scope、変拍子Timing、Sidechain→Gain結合の自動テスト5件
- Standalone実起動、ノード選択、Tension変更、画面キャプチャの目視確認
- VST3 auxiliary input名が `Sidechain` であること
- Steinberg VST3 Validator: 47 passed / 0 failed
  - SideChain Arrangement
  - Bus Activation／Consistency
  - mono／stereo
  - 32-bit／64-bit sample processing
  - variable block size
  - 22.05 kHz–384 kHzおよび非標準sample rate
  - state transition／bypass persistence
- 日英診断ログを実起動で生成し、UTF-8表示と保存先を確認
- VST3のみを含む配布ZIP、第三者ライセンス、SHA-256ファイルを検査

## この環境で保留

- Cubase 13はインストール済みで起動できることまで確認したが、セーフモード
  ダイアログ以降の操作は利用者が後で実施するため中断
- Cubase内での挿入、Sidechainボタン、Sendルーティング、音声発火
- MIDIルーティング、Tempo track、途中再生、Loop、Offline Export
- プロジェクト保存後の再読込
- GitHub Actionsの初回実行（公開リポジトリ作成後）

保留項目が完了するまで「Cubase実機検証済みRelease」とは扱いません。

## 手動Cubaseチェック

1. KissingDuckをベーストラックへInsertする。
2. Sidechainを有効にし、キックのSendを接続する。
3. UIが開き、右上が `Sidechain connected` になることを確認する。
4. Scopeにキック波形と発火マーカーが出ることを確認する。
5. Threshold境界、Hysteresis、Hold-offを変え、二重発火を確認する。
6. MIDI Note Onをブロック途中へ置き、イベント位置を録音比較する。
7. 44.1／48／96 kHzと複数buffer sizeで再生する。
8. Tempo変更、途中再生、Locator loop、Offline Exportを比較する。
9. カーブを編集して保存・再起動し、完全復元を確認する。
10. `%LOCALAPPDATA%\KissingDuck\Logs\KissingDuck.log` を確認する。
