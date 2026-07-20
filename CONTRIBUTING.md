# Contributing / コントリビューション

## 日本語

- Issueで目的と再現手順を明確にしてください。
- 機能ごとに `feature/<短い名前>`、修正ごとに `fix/<短い名前>` を作ります。
- コミットは小さく保ち、日本語で変更内容を簡潔に書きます。
- Audio callbackでは、ヒープ確保、ファイルI/O、ロック、UI呼び出しを行いません。
- DSP変更には決定的な単体テストを追加します。
- PR前にDebug／Releaseテストと、UI変更時の実画面確認を行います。
- Duck/Duck 2や他製品のコード、画像、プリセット、文章を持ち込まないでください。

## English

- Open an issue with a clear goal and reproduction steps.
- Use `feature/<short-name>` for features and `fix/<short-name>` for fixes.
- Keep commits small; this repository uses concise Japanese commit subjects.
- Never allocate, access files, lock, or call UI code from the audio callback.
- Add deterministic unit tests for DSP changes.
- Run Debug/Release tests and visually inspect actual UI changes before a PR.
- Do not contribute code, artwork, presets, or text copied from Duck/Duck 2 or
  any other product.
