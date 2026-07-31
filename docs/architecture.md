# Architecture / アーキテクチャ

## Real-time boundary / リアルタイム境界

The audio callback owns no files, UI calls, locks, heap allocation, formatted
logging, or preset parsing. It operates on preallocated state and communicates
meter/diagnostic snapshots through bounded lock-free queues or atomics.

オーディオコールバックでは、ファイル操作、UI呼び出し、ロック、ヒープ確保、
文字列整形を伴うログ、プリセット解析を行いません。事前確保した状態だけを使い、
メーターや診断情報は有限長のlock-free queueまたはatomicで渡します。

## Modules / モジュール

- `dsp`: quadratic-Bezier envelope, static curve presets, smoothing, sample-accurate timing, and audio trigger detector
- `visualization`: bounded atomic trigger/output scope snapshots
- `state`: versioned parameters and editable Bezier envelope state
- `ui`: node/Bezier-handle editor, pictured curve presets, scopes, meters, connection and latency guidance
- `diagnostics`: rate-limited user-facing messages outside the audio callback
- `plugin`: host buses, automation, MIDI events, state and UI integration

## MVP bus layout / MVPバス構成

- Main input: mono or stereo
- Side-chain input: optional mono or stereo auxiliary bus
- Main output: mono or stereo
- MIDI input: enabled

The VST3 auxiliary input is explicitly named `Sidechain` so Cubase can expose
its side-chain routing control.

## Verification gates / 検証条件

- deterministic DSP unit tests at multiple sample rates and block sizes
- Steinberg VST3 validator
- standalone launch plus saved screenshots at supported scale factors
- Cubase insertion, auxiliary bus visibility, routed kick detection, automation,
  project reload, tempo changes, and offline export comparison
- no completion claim based only on numerical or headless checks
