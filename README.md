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
|MacLayer|基本レイヤー（Mac）|
|WindowsLayer|Windows 用に左下の修飾キーとスクリーンショットを差し替え|
|NumberLayer|数字・記号（A / F / J / − の長押し）|
|BracketsAndArrows|括弧・矢印（Q / R / U / P の長押し）|
|MouseMoveLayer|トラックボールを動かすと自動で有効になり、クリックなどが使える|
|ScrollLayer|右手親指の Space 長押しでトラックボールがスクロールになる|
|BluetoothLayer|接続先の切替（右手親指 Space + 右手内側キー、または左手内側親指の長押し）|
|VirtualDesktopMac / Win|仮想デスクトップ切替（右手親指 Space + K を押しながら H / L）|

Bluetooth の接続先 0〜4 を選ぶと、0 と 2 は Windows、1・3・4 は Mac のレイヤーに切り替わります。

### 書き込み

1. GitHub の Actions タブから最新のビルドを開き、`firmware` をダウンロードする
2. コントローラーをブートローダーモードにすると USB ドライブとして認識されるので、左右それぞれの `.uf2` をコピーする
   - 左手: `tenkeydess_left-akdk_bt1-zmk.uf2`
   - 右手: `tenkeydess_right-akdk_bt1-zmk.uf2`

左右がつながらなくなったときは、`settings_reset-akdk_bt1-zmk.uf2` を左右両方に書き込んで設定を消してから、通常のファームウェアを書き直してください。

ZMK Studio でキーマップを変更した場合は、その内容が本体に保存され `keymap.keymap` より優先されます。リポジトリのキーマップに戻すには、Studio で「Restore Stock Settings」を実行してください。
