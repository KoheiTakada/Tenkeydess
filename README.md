# Tenkeydess
テンキーレスではないです。テンキーです。

- 人差し指トラボ派のための分割オーソリニアです。
- 配列の合理性とエルゴノミクスすぎないクリーンなデザインを両立していることが特徴です。
- Choc V2 19mmピッチ、Tadpoleマウントです。
- [Auto-Keyboard-Design-Kit](https://auto-kdk.pages.dev/)で生成されました。

## プレビュー

- 3Dビュー

![ケースプレビュー](images/Tenkeydess-case-preview.png)

- トップビュー

![トップビュー](images/Tenkeydess-top-view.png)

## パーツリスト

|パーツ名|数量|購入リンク|
|---|---|---|
|ワイヤレスコントローラー|2|https://booth.pm/ja/items/6604431|
|コンスルー(2.5mm, 9pin)|4|https://booth.pm/ja/items/6604431|
|14mmマウスセンサーモジュール|1|https://booth.pm/ja/items/6520217|
|FFCケーブル(6ピン 0.5mmピッチ 50mm)|1|https://www.amazon.co.jp/dp/B0FHQ65HB7|
|バッテリー|2|自己責任でご購入ください|
|USB-Cケーブル|1||
|Choc V2スイッチ|46||
|Chocソケット|46||
|キーキャップ|46||
|ダイオード|46|https://shop.yushakobo.jp/products/a0800di-02-100|
|Tadopoleマウント|8-12||

## ファームウェア

[ZMK](https://zmk.dev/) v0.3.0 で動いています。右手が central（トラックボール・ZMK Studio 対応）、左手が peripheral です。

### キーマップ

![キーマップ](keymap-drawer/keymap.svg)

キーマップの図は `config/keymap.keymap` を変更して push すると GitHub Actions が自動で更新します。

|レイヤー|内容|
|---|---|
|MacLayer|基本レイヤー（Mac）。配列・修飾キー・ショートカットの基準|
|WindowsLayer / AndroidLayer / iOSLayer|OS モード。Mac と同じ指の動きで同じ操作になるよう、修飾キーとショートカット用のキーだけを差し替える|
|NumberLayer|数字・記号（A / F / J / − の長押し）|
|BracketsAndArrows|括弧・矢印（Q / R / U / P の長押し）|
|MouseMoveLayer|トラックボールを動かすと自動で有効になり、クリックなどが使える|
|ScrollLayer|右手親指の Space 長押しでトラックボールがスクロールになる|
|BluetoothLayer|接続先の切替（右手親指 Space + 右手内側キー、または左手内側親指の長押し）|
|VirtualDesktopMac / Win|仮想デスクトップ切替（右手親指 Space + K を押しながら H / L）|
|WindowsMouse / AndroidMouse|OS モードとマウスレイヤーが両方有効なときに自動で重なり、OS 別のキーに差し替える|

#### OS モード

Bluetooth の接続先を選ぶと、OS モードも切り替わります。

|接続先|OS モード|
|---|---|
|0・1|Mac|
|2|Android|
|3|Windows|
|4|iOS|

|操作（Mac での割り当て）|Windows|Android|iOS|
|---|---|---|---|
|左下 Cmd / Opt / Ctrl の位置|Ctrl / Alt / Win|Ctrl / Alt / Meta|Mac と同じ|
|スクショ タップ（Shift+Cmd+4）|範囲選択 Win+Shift+S|Meta+Ctrl+S|範囲選択 Shift+Cmd+4|
|スクショ 長押し（Shift+Cmd+5）|録画 Win+Shift+R（Windows 11 の Snipping Tool）|Meta+Ctrl+S|全画面 Shift+Cmd+3|
|マウスレイヤーの Mission Control（Ctrl+↑）|タスクビュー Win+Tab|履歴 Meta+Tab|Mac と同じ（相当機能なし）|
|仮想デスクトップ（Ctrl+←→）|Win+Ctrl+←→|なし|なし|

再起動すると Mac モードで立ち上がるので、接続先を選び直すと OS モードが戻ります。

### 書き込み

1. GitHub の Actions タブから最新のビルドを開き、`firmware` をダウンロードする
2. コントローラーをブートローダーモードにすると USB ドライブとして認識されるので、左右それぞれの `.uf2` をコピーする
   - 左手: `tenkeydess_left-akdk_bt1-zmk.uf2`
   - 右手: `tenkeydess_right-akdk_bt1-zmk.uf2`

左右がつながらなくなったときは、`settings_reset-akdk_bt1-zmk.uf2` を左右両方に書き込んで設定を消してから、通常のファームウェアを書き直してください。

ZMK Studio でキーマップを変更した場合は、その内容が本体に保存され `keymap.keymap` より優先されます。リポジトリのキーマップに戻すには、Studio で「Restore Stock Settings」を実行してください。
