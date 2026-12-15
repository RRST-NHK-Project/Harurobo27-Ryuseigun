# gui_harurobo27

流星群の機構を、ブラウザ（スマホ / PC）から rosbridge 経由で操作する GUI です。
足回りなどは PS4 コントローラーで操作する前提なので、**この GUI には PS4 のボタンはありません。**
外部ライブラリ（roslib.js など）を使っていないので、インターネットがない会場でも動きます。

## 1. ファイル構成

| ファイル | 説明 |
|:---|:---|
| `web/index.html` | GUI 本体（HTML / CSS / JavaScript を 1 ファイルにまとめている） |
| `launch/gui.launch.py` | rosbridge と、ページを配信する HTTP サーバを起動する |

## 2. 準備（初回のみ）

```bash
sudo apt install ros-jazzy-rosbridge-suite python3-qrcode
```

`python3-qrcode` は起動時に QR コードを表示するためのもの。入れなくても GUI は動く。

## 3. ビルド

```bash
cd ~/ros2_ws_harurobo27 && colcon build --symlink-install --packages-select gui_harurobo27
```

- **gui_ps4 をビルドしていても、このパッケージは別にビルドが必要。**
  `--packages-select gui_ps4` ではそのパッケージしかビルドされない。
  2 つまとめてビルドするなら `--packages-select gui_ps4 gui_harurobo27`。
  （`--packages-select` を付けずに `colcon build` した場合は両方ビルドされている）
- 一度 `--symlink-install` でビルドすれば、`web/index.html` を直したあとは再ビルド不要（ページを再読み込みするだけ）。
  `launch/` にファイルを足したときや `package.xml` / `CMakeLists.txt` を変えたときは再ビルドする。

## 4. 起動

```bash
source ~/ros2_ws_harurobo27/install/setup.bash && ros2 launch gui_harurobo27 gui.launch.py
```

ターミナルに出る URL（既定 `http://<PC の IP>:8001`）か QR コードをブラウザで開く。左上の丸が緑なら接続済み。

| launch 引数 | 既定値 | 説明 |
|:---|:---|:---|
| `http_port` | `8001` | Web ページを配信するポート（gui_ps4 の 8000 とぶつからないようにしている） |
| `ws_port` | `9090` | rosbridge の WebSocket ポート |
| `rosbridge` | `true` | rosbridge を起動する。gui_ps4 と同時に起動するときは片方を `false` にする（同じ 9090 を使い回せる） |
| `qr` | `true` | 起動時に URL と QR コードを表示する |

## 5. 画面

**サイコロ**

| 項目 | 選択肢 |
|:---|:---|
| 幅 | 開 / 閉 |
| サイコロの回転 | 90° / 180° / 270° |
| 手首の回転 | 0° / 45° / 90° |

- ボタンを押したときに **1 回だけ** publish する（押しっぱなしで送り続けることはしない）。
- 最後に送った値がオレンジ色になる。下の「送信ログ」に送った内容が出る。
- 未接続のときはボタンが押せない。
- 右上の「設定」で rosbridge の URL と各トピック名を変えられる（ブラウザに保存される）。

## 6. トピック

すべて GUI → ROS、型は `std_msgs/msg/Int16`。

| トピック | 値 | latch | 説明 |
|:---|:---|:---|:---|
| `/dice/width` | `1` = 開, `0` = 閉 | あり | 幅の開閉 |
| `/dice/rotate` | `90` / `180` / `270` | なし | サイコロの回転角 [deg] |
| `/dice/wrist` | `0` / `45` / `90` | あり | 手首の回転角 [deg] |

- latch あり（transient_local）のトピックは、受信ノードを後から起動しても最後の値を受け取れる。
  受信側で最後の値も受け取りたい場合は、subscriber の QoS を `transient_local` にする。
- `/dice/rotate` は「動作」なので latch しない（後から起動したノードが昔の回転をもう一度実行しないように）。
  回転角が「今の向きからの相対角」か「絶対角」かは受信ノード側で決める。

動作確認:

```bash
ros2 topic echo /dice/width
```

## 7. 検証状況

- colcon build は通る。
- PC のブラウザから本物の rosbridge につなぎ、3 トピックとも `ros2 topic echo` で値が届くことを確認した。
- スマホでの表示・操作、受信ノード・実機での動作は **未検証**（受信ノードはまだない）。
