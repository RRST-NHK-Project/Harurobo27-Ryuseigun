# topic_practice — トピック通信（tx / rx）の練習

`cpp_pubsub`（talker / listener）と入門スライド 04・05 の次にやる練習です。
**動かして観察 → コマンドで覗く → 自分で書く** の順に進みます。

## ノード一覧

| 実行ファイル | 種類 | 配信（tx） | 購読（rx） | パラメータ |
|:---|:---|:---|:---|:---|
| `tx_counter` | 完成品 | `count` (std_msgs/msg/Int32) | — | `period_ms` (int, 既定 500) |
| `rx_counter` | 完成品 | — | `count` (std_msgs/msg/Int32) | — |
| `ex1_tx_twist` | 演習1 | `cmd_vel` (geometry_msgs/msg/Twist) | — | — |
| `ex2_rx_twist` | 演習2 | — | `cmd_vel` (geometry_msgs/msg/Twist) | — |
| `ex3_relay` | 演習3 | `count_doubled` (Int32) | `count` (Int32) | — |

解答例は `docs/answers/topic_practice/` にあります（`COLCON_IGNORE` 済み）。
演習ファイルは TODO を埋めなくてもビルドは通ります。

## 0. ビルド

```bash
cd ~/ros2_ws_harurobo27/src          # いつも colcon build している場所
colcon build --packages-select topic_practice
source install/setup.bash            # 新しいターミナルを開くたびに必要
```

> ハマりどころ: ビルドし直したのに挙動が変わらない → `source` し忘れ / 別ターミナルで古いノードが動いたまま。

## 1. 送信と受信を動かす（tx → rx）

ターミナルを 2 つ開きます。

```bash
# ターミナル A
ros2 run topic_practice tx_counter
# ターミナル B
ros2 run topic_practice rx_counter
```

試してみること:

- [ ] A だけ動かす → B を後から起動。rx は **途中の番号から** 受け取り始める（過去分は届かない）
- [ ] A を Ctrl+C して再起動 → B に「番号が連続していない」WARN が出る
- [ ] B だけ動かして A を止める → 何も来ないがエラーにもならない（相手がいなくても平気）
- [ ] `ros2 run topic_practice tx_counter --ros-args -p period_ms:=100` で速くする

## 2. コマンドでトピックを覗く

tx_counter と rx_counter を動かしたまま、3 つ目のターミナルで:

```bash
ros2 node list                 # /tx_counter /rx_counter
ros2 topic list                # /count が見える
ros2 topic info /count -v      # 型、Publisher 数・Subscription 数
ros2 topic echo /count         # 中身を表示（自分も rx の 1 人になる）
ros2 topic hz /count           # 何 Hz で来ているか（period_ms を変えて比べる）
ros2 interface show std_msgs/msg/Int32
rqt_graph                      # ノードとトピックのつながりを図で見る
```

**ノードを書かずに送る（tx の代わり）:**

```bash
# tx_counter を止めて、rx_counter だけ動かした状態で
ros2 topic pub --once /count std_msgs/msg/Int32 "{data: 100}"
ros2 topic pub -r 2 /count std_msgs/msg/Int32 "{data: 7}"   # 2 Hz で送り続ける
```

## 3. 名前と型が合わないと届かない

```bash
# rx 側のトピック名を count2 に付け替える（リマップ）
ros2 run topic_practice rx_counter --ros-args -r count:=count2
```

- [ ] tx_counter の値が届かなくなることを確認
- [ ] `ros2 topic pub --once /count2 std_msgs/msg/Int32 "{data: 1}"` なら届く
- [ ] `ros2 topic pub --once /count std_msgs/msg/String "{data: 'a'}"` → 名前が同じでも型が違うので rx には届かない

> ポイント: トピックは **「名前」と「型」が一致した相手** にだけ届く。
> 実機で「動かない」の多くはここ（`/cmd_vel` と `cmd_vel`、名前空間、型の違い）。

## 4. 演習1 — Twist を送る（`ex1_tx_twist.cpp`）

`topic_practice/src/ex1_tx_twist.cpp` の TODO(1)〜(3) を埋める。

```bash
colcon build --packages-select topic_practice && source install/setup.bash
ros2 run topic_practice ex1_tx_twist
ros2 topic echo /cmd_vel            # 別ターミナル
```

- [ ] linear.x が -0.5〜0.5 でゆれていれば OK
- [ ] `ros2 interface show geometry_msgs/msg/Twist` で Twist の構造を確認

## 5. 演習2 — Twist を受け取る（`ex2_rx_twist.cpp`）

TODO(1)〜(2) を埋める。ex1 と同時に動かして確認。ex1 がまだなら:

```bash
ros2 topic pub -r 1 /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.2}, angular: {z: 0.5}}"
```

- [ ] 「前進 v=0.20 w=0.50 旋回半径 r=0.40 m」のように出れば OK

## 6. 演習3 — 受けて、加工して、送る（`ex3_relay.cpp`）

```bash
ros2 run topic_practice tx_counter
ros2 run topic_practice ex3_relay
ros2 topic echo /count_doubled
```

- [ ] 0, 2, 4, 6 … と流れれば OK
- [ ] `rqt_graph` で `tx_counter → /count → ex3_relay → /count_doubled` になっているか確認
- [ ] 追加課題: rx_counter を `-r count:=count_doubled` で起動するとどうなる？（WARN が出る理由を考える）

## 次のステップ

- 実機のノード（`teleop_tools`、`ros2can`）が **どのトピックを tx / rx しているか** を `ros2 topic info -v` と `rqt_graph` で調べて、この表と同じ形で書き出してみる
- 自作メッセージ型（`.msg`）、QoS（キューの深さ・reliable / best_effort）
