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
#include <std_msgs/msg/int16.hpp>
#include <std_msgs/msg/int32_multi_array.hpp>
#include "common/PacketController.hpp"

// 以下マイコンに合わせて設定
#define TX_DEVICE_ID 1 // 送信先マイコンのID
#define RX_DEVICE_ID 1 // 受信先マイコンのID

#define TX16NUM 24 // 送信データ数
#define RX16NUM 17 // 受信データ数

#define PUBLISH_RATE_MS 50 // publish周期(ms), 短くしすぎるとマイコンが処理しきれなくなるので注意

// スティックのデッドゾーン
#define DEADZONE_L 0.3
#define DEADZONE_R 0.3

//追加
bool rise = false;
int tick = 0;
#define SV_left_front TR1      //左前　変数名変更   縮む:ソレノイドtrue、伸びる:ソレノイドfalse
#define SV_right_front TR2     //右前　変数名変更   縮む:ソレノイドtrue、伸びる:ソレノイドfalse
#define SV_left_back TR3       //左後　変数名変更   縮む:ソレノイドtrue、伸びる:ソレノイドfalse
#define SV_right_back TR4      //右後　変数名変更   縮む:ソレノイドtrue、伸びる:ソレノイドfalse
#define SV_center_caster TR5   //キャスター中央　変数名変更    縮む:ソレノイドfalse、伸びる:ソレノイドtrue

#define MD_left_front MD1      //左前　変数名変更
#define MD_left_back MD2       //左後　変数名変更
#define MD_right_front MD3     //右前　変数名変更
#define MD_right_back MD4      //右後　変数名変更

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
        
        syoukou_step_sub_ = this->create_subscription<std_msgs::msg::Int16>(
            "/syoukou/step",
            10,
            std::bind(&HardWareControl::syoukou_step_callback,
                      this,
                      std::placeholders::_1));

        RCLCPP_INFO(get_logger(),
                    "serial_tx_%d started.", tx_device_id_);
    }

private:
    void ps4_listener_callback(const sensor_msgs::msg::Joy::SharedPtr msg) {

        // コントローラーの入力を取得、使わない入力はコメントアウト推奨
        // float LS_X = -1 * msg->axes[0];
        // float LS_Y = msg->axes[1];
        // float RS_X = -1 * msg->axes[3];
        // float RS_Y = msg->axes[4];

        // bool CROSS = msg->buttons[0];
        //bool CIRCLE = msg->buttons[1];
        // bool TRIANGLE = msg->buttons[2];
        // bool SQUARE = msg->buttons[3];

        // bool LEFT = msg->axes[6] == 1.0;
        // bool RIGHT = msg->axes[6] == -1.0;
        // bool UP = msg->axes[7] == 1.0;
        // bool DOWN = msg->axes[7] == -1.0;

        // bool L1 = msg->buttons[4];
        // bool R1 = msg->buttons[5];

        // float L2_DIGITAL = (-1 * msg->axes[2] + 1) / 2;
        // float R2_DIGITAL = (-1 * msg->axes[5] + 1) / 2;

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
        std_msgs::msg::Int16MultiArray msg;
        msg.data = ctrlPkt_.toVector();

        publisher_->publish(msg);
    }

    void syoukou_step_callback(const std_msgs::msg::Int16::SharedPtr msg) {
        
        //RCLCPP_INFO(get_logger(), "受信: data=%d", msg->data);
        
        //キャスター下げ
        if(msg->data == 1) {
            ctrlPkt_.setTR(SV_center_caster, true);
            std::cout << "1キャスター下げ" << std::endl;
        }
        //前２輪上げ
        else if(msg->data == 2) {
            ctrlPkt_.setTR(SV_left_front, true);
            ctrlPkt_.setTR(SV_right_front, true);
            std::cout << "2前２輪上げ" << std::endl;
        }
        //前進(前２輪壁超え)
        else if(msg->data == 3) {
            ctrlPkt_.setMD(MD_left_front, 50);
            ctrlPkt_.setMD(MD_right_front, 50);
            ctrlPkt_.setMD(MD_left_back, 50);
            ctrlPkt_.setMD(MD_right_back, 50);
            std::cout << "3前進(前２輪壁超え)" << std::endl;
        }
        //前２輪下げ
        else if(msg->data == 4) {
            ctrlPkt_.setTR(SV_left_front, false);
            ctrlPkt_.setTR(SV_right_front, false);
            std::cout << "4前２輪下げ" << std::endl;
        }
        //キャスター上げ
        else if(msg->data == 5) {
            ctrlPkt_.setTR(SV_center_caster, false);
            std::cout << "5キャスター上げ" << std::endl;
        }
        //前進(キャスター壁超え)
        else if(msg->data == 6) {
            ctrlPkt_.setMD(MD_left_front, 50);
            ctrlPkt_.setMD(MD_right_front, 50);
            ctrlPkt_.setMD(MD_left_back, 50);
            ctrlPkt_.setMD(MD_right_back, 50);
            std::cout << "6前進(キャスター壁超え)" << std::endl;
        }
        //キャスター下げ
        else if(msg->data == 7) {
            ctrlPkt_.setTR(SV_center_caster, true);
            std::cout << "7キャスター下げ" << std::endl;
        }
        //後２輪上げ
        else if(msg->data == 8) {
            ctrlPkt_.setTR(SV_left_back, true);
            ctrlPkt_.setTR(SV_right_back, true);
            std::cout << "8後２輪上げ" << std::endl;
        }
        //前進(後２輪壁超え)
        else if(msg->data == 9) {
            ctrlPkt_.setMD(MD_left_front, 50);
            ctrlPkt_.setMD(MD_right_front, 50);
            ctrlPkt_.setMD(MD_left_back, 50);
            ctrlPkt_.setMD(MD_right_back, 50);
            std::cout << "9前進(後２輪壁超え)" << std::endl;
        }
        //後２輪下げ
        else if(msg->data == 10) {
            ctrlPkt_.setTR(SV_left_back, false);
            ctrlPkt_.setTR(SV_right_back, false);
            std::cout << "10後２輪下げ" << std::endl;
        }
        //キャスター上げ
        else if(msg->data == 11) {
            ctrlPkt_.setTR(SV_center_caster, false);
            std::cout << "11キャスター上げ" << std::endl;
        }

    }

    void sensor_callback(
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
    rclcpp::Subscription<std_msgs::msg::Int16>::SharedPtr syoukou_step_sub_;
    rclcpp::TimerBase::SharedPtr timer_;

    PacketController ctrlPkt_;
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