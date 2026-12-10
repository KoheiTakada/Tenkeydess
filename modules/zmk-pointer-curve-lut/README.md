# zmk-pointer-curve-lut (ZMK v0.3.0 Input Processor Module)

Pointer-Curve-Tuner が出力する 32〜64 点の連続単調ルックアップテーブル（`curve-lut`、倍率は 1/1000 の整数）を使って、トラックボール等のポインタ入力を加速する ZMK v0.3.0 互換インプットプロセッサです。

## 特徴
- **時間窓ベースの 2D ベクトル速度**: 直近 `velocity-window-ms`（既定 40 ms）の 2D 移動量合計を経過時間で割り、4 ms 以内に連続到着したレポートは同一バケットに統合します。BLE や分割キーボードの中継でレポートが束になって届いても速度が膨らみません。
- **等方スケーリング**: 1 フレーム内の X/Y に同一倍率を適用するため、斜め移動の歪みがありません。
- **余りの持ち越し**: `track-remainders;` により 1/1000 単位の端数を X/Y 別に持ち越し、低速時の精密操作を滑らかに保持します。`idle-timeout-ms`（既定 150 ms）以上の休止では速度窓のみリセットし端数は保持するため、`0.25x` での 1 カウントずつのゆっくりした微調整でも止まりません。
- **浮動小数点不使用**: すべて整数固定小数点演算（nRF52840 等で軽量に動作）。

## ZMK 設定への組み込み方法

1. `config/west.yml` にモジュールを追加するか、ローカルビルド時に `-DZEPHYR_EXTRA_MODULES=/path/to/Pointer-Curve-Tuner/zmk-module` を指定します。
2. Pointer-Curve-Tuner が書き出した `tenkeydess_curve_lut.dtsi` をキーボードのオーバーレイから `#include` します。
3. **重要**: このカーブが唯一の倍率処理になるよう、`&trackball_listener` の `input-processors` チェーンの**先頭**（`&zip_xy_transform` や `&zip_temp_layer` より前、他の倍率・加速プロセッサなし）に `&zip_tenkeydess_curve` を配置してください。
4. `Kconfig` の `CONFIG_ZMK_INPUT_PROCESSOR_CURVE_LUT` は devicetree ノードが有効なら自動で `y` になります。
