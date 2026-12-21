/*
Serial_Bridgeノードのホスト側プログラム
Copyright (c) 2025 RRST-NHK-Project
SPDX-License-Identifier: MIT
*/

#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>
#include <vector>

// ROS
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include <std_msgs/msg/int16_multi_array.hpp>
#include <std_msgs/msg/int32_multi_array.hpp>
#include "common/PacketController.hpp"

// 以下マイコンに合わせて設定
#define TX_DEVICE_ID 1 // 送信先マイコンのID
#define RX_DEVICE_ID 1 // 受信先マイコンのID

#define TX16NUM 24 // 送信データ数
#define RX16NUM 17 // 受信データ数

#define PUBLISH_RATE_MS 20 // publish周期(ms), 短くしすぎるとマイコンが処理しきれなくなるので注意

// スティックのデッドゾーン
#define DEADZONE_L 0.3
#define DEADZONE_R 0.3

//追加
#define JOY_TIMEOUT_SEC 0.5  // joyがこの秒数来なかったら停止
float target_v[4] = {0.0, 0.0, 0.0, 0.0}; // 目標速度（rps）
    /*
    v[0] = 左前(MD1)    v[1] = 右前(MD3)
    v[2] = 左後(MD2)    v[3] = 右後(MD4)
    */
#define PI 3.1415926
#define max_target_move_rps 100.0 // 最大目標移動速度　※PIDなしではpwm値　
#define max_turn_rps 50.0  //旋回速度(rps) ※PIDなしではpwm値
const float speed_LOW = 0.3;
const float speed_HIGH = 1;
#define MD_left_front MD1 //左前　変数名変更
#define MD_left_back MD2  //左後　変数名変更
#define MD_right_front MD3//右前　変数名変更
#define MD_right_back MD4 //右後　変数名変更



class HardWareControl : public rclcpp::Node {
public:
    HardWareControl(uint8_t tx_device_id, uint8_t rx_device_id)
        : Node("hardware_control_" + std::to_string(tx_device_id)),
          tx_device_id_(tx_device_id),
          rx_device_id_(rx_device_id) {

        /*
        マイコンに送信される配列"data_"
        debug: 機能未割り当て, MD: モータードライバー, TR: トランジスタ
        | data[n] | 詳細 | 範囲 |
        | ---- | ---- | ---- |
        | data[0] | debug | 0 or 1 |
        | data[1] | MD1 | -100 ~ 100 |
        | data[2] | MD2 | -100 ~ 100 |
        | data[3] | MD3 | -100 ~ 100 |
        | data[4] | MD4 | -100 ~ 100 |
        | data[5] | MD5 | -100 ~ 100 |
        | data[6] | MD6 | -100 ~ 100 |
        | data[7] | MD7 | -100 ~ 100 |
        | data[8] | MD8 | -100 ~ 100 |
        | data[9] | Servo1 | 0 ~ 270 |
        | data[10] | Servo2 | 0 ~ 270 |
        | data[11] | Servo3 | 0 ~ 270 |
        | data[12] | Servo4 | 0 ~ 270 |
        | data[13] | Servo5 | 0 ~ 270 |
        | data[14] | Servo6 | 0 ~ 270 |
        | data[15] | Servo7 | 0 ~ 270 |
        | data[16] | Servo8 | 0 ~ 270 |
        | data[17] | TR1 | 0 or 1|
        | data[18] | TR2 | 0 or 1|
        | data[19] | TR3 | 0 or 1|
        | data[20] | TR4 | 0 or 1|
        | data[21] | TR5 | 0 or 1|
        | data[22] | TR6 | 0 or 1|
        | data[23] | TR7 | 0 or 1|
        | data[24] | TR8 | 0 or 1|
        */

        last_joy_time_ = this->now();
        // joyノードのSubscribe
        joy_sub_ = this->create_subscription<sensor_msgs::msg::Joy>(
            "joy", 10,
            std::bind(&HardWareControl::ps4_listener_callback, this, std::placeholders::_1));

        // seial_bridgeへpublish
        publisher_ = this->create_publisher<std_msgs::msg::Int16MultiArray>(
            "serial_tx_" + std::to_string(tx_device_id_), 10);

        // timer_callbackを呼び出すタイマーを作成
        timer_ = create_wall_timer(
            std::chrono::milliseconds(PUBLISH_RATE_MS),
            std::bind(&HardWareControl::publisher_timer_callback, this));

        sensor_sub_ = this->create_subscription<std_msgs::msg::Int16MultiArray>(
            "serial_rx_" + std::to_string(rx_device_id_),
            10,
            std::bind(&HardWareControl::sensor_callback,
                      this,
                      std::placeholders::_1));

        RCLCPP_INFO(get_logger(),
                    "serial_tx_%d started.", tx_device_id_);
    }

private:
    void ps4_listener_callback(const sensor_msgs::msg::Joy::SharedPtr msg) {
        last_joy_time_ = this->now();   // joyを受け取った時刻を記録
        // コントローラーの入力を取得、使わない入力はコメントアウト推奨
        float LS_X = -1 * msg->axes[0];
        float LS_Y = msg->axes[1];
        float RS_X = -1 * msg->axes[3];
        float RS_Y = msg->axes[4];

        // bool CROSS = msg->buttons[0];
        // bool CIRCLE = msg->buttons[1];
        // bool TRIANGLE = msg->buttons[2];
        // bool SQUARE = msg->buttons[3];

        // bool LEFT = msg->axes[6] == 1.0;
        // bool RIGHT = msg->axes[6] == -1.0;
        // bool UP = msg->axes[7] == 1.0;
        // bool DOWN = msg->axes[7] == -1.0;

        // bool L1 = msg->buttons[4];
        // bool R1 = msg->buttons[5];

        // float L2_DIGITAL = (-1 * msg->axes[2] + 1) / 2;
        float R2_DIGITAL = (-1 * msg->axes[5] + 1) / 2;

        // bool L2 = msg->buttons[6];
        // bool R2 = msg->buttons[7];

        // bool SHARE = msg->buttons[8];
        // bool OPTION = msg->buttons[9];
        // bool PS = msg->buttons[10];

        // bool L3 = msg->buttons[11];
        // bool R3 = msg->buttons[12];

        // static bool last_option = false;
        // static bool option_latch = false;

        // static bool last_share = false;
        // static bool share_latch = false;

        // 以降、配列data_を操作する

        //deadzone処理
        if (std::abs(LS_X) < DEADZONE_L) {
            LS_X = 0;
        }
        if (std::abs(LS_Y) < DEADZONE_L) {
            LS_Y = 0;
        }
        if (std::abs(RS_X) < DEADZONE_R) {
            RS_X = 0;
        }
        if (std::abs(RS_Y) < DEADZONE_R) {
            RS_Y = 0;
        }

        //LSスティック角度の算出
        float LS_radian = std::atan2(LS_Y, LS_X);

        //速度の算出・・・pwm値として出力したいため、範囲を-255~255に収める（実際はもっと下げるべきdevでは-100~100）
        //スピード比率 R2の値をspeed_low ~ speed_HIGHに収める R2が離れていてもspeed_Lowが出力される
        float speed_ratio = speed_LOW + (speed_HIGH - speed_LOW) * R2_DIGITAL;
        if(LS_X || LS_Y){   //水平移動
            // LSスティックの入力に基づいて正射影を求め、モーターの出力方向に変換
            target_v[0] = max_target_move_rps * speed_ratio * -std::cos((PI / 4.0) - LS_radian);
            target_v[1] = max_target_move_rps * speed_ratio * -std::cos((PI / 4.0) + LS_radian);
            target_v[2] = max_target_move_rps * speed_ratio * +std::cos((PI / 4.0) + LS_radian);
            target_v[3] = max_target_move_rps * speed_ratio * +std::cos((PI / 4.0) - LS_radian);
        }
        else if(RS_X > 0){  //左旋回
            for(int i=0;i<4;i++)
                target_v[i] = max_turn_rps;
        }
        else if(RS_X < 0){  //右旋回
            for(int i=0;i<4;i++)
                target_v[i] = -max_turn_rps;
        }
        else{   //スティックが傾いていないときは停止
            for(int i=0;i<4;i++)
                target_v[i] = 0;
        }       
        ctrlPkt_.setMD(MD_left_front, target_v[0]);
        ctrlPkt_.setMD(MD_right_front, target_v[1]);
        ctrlPkt_.setMD(MD_left_back, target_v[2]);
        ctrlPkt_.setMD(MD_right_back, target_v[3]);
        // 500 ms に1回だけ表示
        RCLCPP_INFO_THROTTLE(this->get_logger(), *this->get_clock(), 500,"MD: %f, %f, %f, %f", target_v[0], target_v[1], target_v[2], target_v[3]);

        // デバッグ用
        // RCLCPP_INFO(
        //     get_logger(),
        //     "ctrlPkt_[1-4]=[%d,%d,%d,%d], data_[9-12]=[%d,%d,%d,%d]",
        //     ctrlPkt_[1], ctrlPkt_[2], ctrlPkt_[3], ctrlPkt_[4],
        //     ctrlPkt_[9], ctrlPkt_[10], ctrlPkt_[11], ctrlPkt_[12]);

        // 配列操作ここまで
    }

    // publish
    void publisher_timer_callback() {
        double blank = (this->now() - last_joy_time_).seconds();

        if (blank > JOY_TIMEOUT_SEC) {
            // joyが途切れた → 全輪停止
            for (int i = 0; i < 4; i++) {
                target_v[i] = 0;
            }
            ctrlPkt_.setMD(left_front, 0);
            ctrlPkt_.setMD(right_front, 0);
            ctrlPkt_.setMD(left_back, 0);
            ctrlPkt_.setMD(right_back, 0);

            if (!joy_timeout_) {  // 途切れた瞬間だけ警告
                RCLCPP_WARN(this->get_logger(),
                            "joy timeout (%.2f s). Motors stopped. Check controller / joy_node.", blank);
                joy_timeout_ = true;
            }
        } else if (joy_timeout_) {  // 復帰した瞬間だけ通知
            RCLCPP_INFO(this->get_logger(), "joy recovered.");
            joy_timeout_ = false;
        }

        std_msgs::msg::Int16MultiArray msg;
        msg.data = ctrlPkt_.toVector();
        publisher_->publish(msg);
    }

    void
    sensor_callback(
        const std_msgs::msg::Int16MultiArray::SharedPtr msg) {

        // int16_t ENC1 = msg->data[1];
        // int16_t ENC2 = msg->data[2];
        // int16_t ENC3 = msg->data[3];
        // int16_t ENC4 = msg->data[4];
        // int16_t ENC5 = msg->data[5];
        // int16_t ENC6 = msg->data[6];
        // int16_t ENC7 = msg->data[7];
        // int16_t ENC8 = msg->data[8];

        // int16_t SW1 = msg->data[9];
        // int16_t SW2 = msg->data[10];
        // int16_t SW3 = msg->data[11];
        // int16_t SW4 = msg->data[12];
        // int16_t SW5 = msg->data[13];
        // int16_t SW6 = msg->data[14];
        // int16_t SW7 = msg->data[15];
        // int16_t SW8 = msg->data[16];

        // 以降、受信データを使った処理を記述

        // 受信データ処理ここまで
    }

    uint8_t tx_device_id_;
    uint8_t rx_device_id_;

    rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr joy_sub_;
    rclcpp::Publisher<std_msgs::msg::Int16MultiArray>::SharedPtr publisher_;
    rclcpp::Subscription<std_msgs::msg::Int16MultiArray>::SharedPtr sensor_sub_;
    rclcpp::TimerBase::SharedPtr timer_;

    PacketController ctrlPkt_;
    rclcpp::Time last_joy_time_;   // 最後にjoyを受け取った時刻
    bool joy_timeout_ = false;     // タイムアウト中かどうか（ログを1回だけ出すため）
};

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);

    // figletでノード名を表示
    std::string figletout = "figlet Serial Bridge Host";
    int result = std::system(figletout.c_str());
    if (result != 0) {
        std::cerr << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!"
                  << std::endl;
        std::cerr << "Please install 'figlet' with the following command:"
                  << std::endl;
        std::cerr << "sudo apt install figlet" << std::endl;
        std::cerr << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!"
                  << std::endl;
    }

    rclcpp::executors::MultiThreadedExecutor exec;

    auto hardware_control = std::make_shared<HardWareControl>(TX_DEVICE_ID, RX_DEVICE_ID);
    exec.add_node(hardware_control);
    exec.spin();

    rclcpp::shutdown();
    return 0;
}