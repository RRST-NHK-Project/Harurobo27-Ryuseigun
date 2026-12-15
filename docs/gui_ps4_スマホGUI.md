# gui_ps4 — スマホ GUI（rosbridge）

スマホのブラウザから操作する仮想 PS4 コントローラー。rosbridge 経由で **`/joy`（`sensor_msgs/msg/Joy`）を PS4 と同じ並びで publish** するので、
`/joy` を購読している既存ノード（`dev` の omni_stick / omni_crossKey、`teleop_tools` の各 host ノード）を**書き換えずに**そのまま動かせる。
あわせて `/serial_rx_1`（`std_msgs/msg/Int16MultiArray`）の中身を画面中央に表示する。

- ソース: `src/gui_ps4/`（パッケージ名・フォルダ名は 2026-12-14 に `harurobo27_gui` → `harurobo27_gui_ps4`、2026-12-15 に `gui_ps4` へ変更）
- Web ページは `web/index.html` 1 ファイル。roslib.js などの外部ライブラリは使わず、rosbridge の JSON プロトコルを直接話すので**インターネットなしで動く**。

## 準備（初回のみ）

```bash
sudo apt install ros-jazzy-rosbridge-suite python3-qrcode
cd ~/ros2_ws_harurobo27 && colcon build --symlink-install --packages-select gui_ps4
```

## 起動

```bash
source ~/ros2_ws_harurobo27/install/setup.bash
ros2 launch gui_ps4 gui.launch.py
```

スマホを PC と同じネットワーク（Wi-Fi / テザリング）につなぎ、ブラウザで `http://<PC の IP>:8000` を開く。
起動の 2 秒後に、ターミナルに URL と QR コードが出る（2026-12-14 追加。QR コードは `python3-qrcode` が入っているときだけ。なければ URL の文字だけ）。
PC の IP は `hostname -I` でも確認できる。ページを開くと自動で `ws://<同じ IP>:9090` の rosbridge に接続する（左上の丸が緑なら接続済み）。

| launch 引数 | 既定値 | 説明 |
|:---|:---|:---|
| `http_port` | `8000` | Web ページを配信するポート |
| `ws_port` | `9090` | rosbridge の WebSocket ポート（変えたらページの「設定」で URL も変える） |
| `qr` | `true` | 起動時に URL と QR コードを表示する |

ページ右上の「設定」で rosbridge の URL、Joy のトピック名、表示するトピック名を変えられる（スマホのブラウザに保存される）。

## トピック

| トピック | 型 | 向き | 説明 |
|:---|:---|:---|:---|
| `/joy` | `sensor_msgs/msg/Joy` | GUI → ROS | 変化したらすぐ送る。操作中は 20 Hz で送り続け、中立に戻ったら中立を 6 回送って送信をやめる。`frame_id` は `web_gui` |
| `/serial_rx_1` | `std_msgs/msg/Int16MultiArray` | ROS → GUI | 10 Hz に間引いて表示 |

### Joy の並び（joy_node + PS4 と同じ）

| axes | 内容 | | buttons | 内容 |
|:---|:---|:---|:---|:---|
| 0 | 左スティック X（左が +） | | 0 | × |
| 1 | 左スティック Y（上が +） | | 1 | ○ |
| 2 | L2（離す 1 / 押す -1） | | 2 | △ |
| 3 | 右スティック X（左が +） | | 3 | □ |
| 4 | 右スティック Y（上が +） | | 4 / 5 | L1 / R1 |
| 5 | R2（離す 1 / 押す -1） | | 6 / 7 | L2 / R2（少しでも押すと 1） |
| 6 | 十字キー X（左が +） | | 8 / 9 / 10 | SHARE / OPTIONS / PS |
| 7 | 十字キー Y（上が +） | | 11 / 12 | L3 / R3（GUI になし、常に 0） |

L2 / R2 は横長のバーで、**中央側に向かってなぞるほど深く押した扱い**になる（omni_stick の R2 速度調整用）。

## 安全まわり・ハマりどころ

- 指を離すとスティック・ボタンは中立に戻る。アプリ切り替え・画面ロック・設定画面を開いたときも中立を送ってから止まる。
- **Wi-Fi が切れた場合は最後の値のまま止まる可能性がある。** 今の omni_stick などは最後に受けた `/joy` の値で動き続けるので、
  ロボット側で「`/joy` が一定時間来なければ停止」するウォッチドッグを入れるのが望ましい（未実装）。
- 実機の PS4 コントローラーの `joy_node` と同時に起動すると `/joy` が混ざる。どちらか片方だけにする。
- GUI のページを複数の端末やタブで開いている場合、**同時に操作すると `/joy` の値が混ざる**（例: R1 が `0101…` と交互になる）。
  触っていないページは送信しないようにしてあるが、操作する端末は 1 台にする。
  （2026-12-14 修正: 以前は触っていないページも中立を 20 Hz で送り続けていたため、R1 長押しで `0101…` になっていた）
- 縦向きだと「横向きにしてください」と出る。Android Chrome は「全画面」ボタンで全画面 + 横向き固定になる（iOS Safari は全画面非対応）。
- ファイアウォール（ufw）を有効にしている場合は 8000 / 9090 番ポートを開ける。

## 検証状況（2026-12-13）

- colcon build は通る。
- PC のブラウザ（スマホサイズ表示）と、rosbridge の代わりにした簡易 WebSocket サーバで、送られる JSON と Joy の値・符号を確認済み。
- 2026-12-14: Android のスマホから本物の rosbridge につないで操作できた（作業者が確認）。ページを 2 つ開いた状態で R1 を長押ししても値が混ざらないことを、簡易サーバで確認済み。
- **未検証**: 修正後のページでの実機スマホの R1 長押し、実機ロボットでの動作。
