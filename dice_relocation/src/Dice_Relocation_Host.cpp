/*
Serial_Bridgeノードのホスト側プログラム
Copyright (c) 2025 RRST-NHK-Project
SPDX-License-Identifier: MIT
*/

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <thread>
#include <vector>

// ROS
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include <std_msgs/msg/int16_multi_array.hpp>
#include <std_msgs/msg/int32_multi_array.hpp>
#include <std_msgs/msg/int16.hpp>
#include "common/PacketController.hpp"

// 以下マイコンに合わせて設定
#define TX_DEVICE_ID 1
#define RX_DEVICE_ID 1
#define TX16NUM 24
#define RX16NUM 17
#define PUBLISH_RATE_MS 20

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
        
        
        // GUI：回転操作
        dice_rotate_sub_ =
            this->create_subscription<std_msgs::msg::Int16>(
                "/dice/rotate", 10,
                [this](const std_msgs::msg::Int16::SharedPtr msg) {
                    servo3_angle_ = std::clamp(
                        static_cast<int>(msg->data), 0, 270);

                    ctrlPkt_.setServo(SERVO3, servo3_angle_);

                    RCLCPP_INFO(get_logger(),
                        "GUI Rotate: %d", servo3_angle_);
                });

        // GUI：手首操作
        dice_wrist_sub_ =
            this->create_subscription<std_msgs::msg::Int16>(
                "/dice/wrist", 10,
                [this](const std_msgs::msg::Int16::SharedPtr msg) {
                    int angle = std::clamp(
                        static_cast<int>(msg->data), 0, 270);

                    ctrlPkt_.setServo(SERVO1, angle);

                    RCLCPP_INFO(get_logger(),
                        "GUI Wrist: %d", angle);
                });

        // GUI：開閉操作
        dice_width_sub_ =
            this->create_subscription<std_msgs::msg::Int16>(
                "/dice/width", 10,
                [this](const std_msgs::msg::Int16::SharedPtr msg) {

                    if (msg->data == 1) {
                        servo2_direction_ = 1;
                    } else if (msg->data == -1) {
                        servo2_direction_ = -1;
                    } else {
                        servo2_direction_ = 0;
                    }
                });

        publisher_ = this->create_publisher<std_msgs::msg::Int16MultiArray>(
            "serial_tx_" + std::to_string(tx_device_id_), 10);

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
        if (msg->buttons.size() < 6 || msg->axes.size() < 8) {
            stop_momentary_outputs();
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 1000,
                                 "Invalid /joy: buttons=%zu axes=%zu",
                                 msg->buttons.size(), msg->axes.size());
            return;
        }//ントローラーから受け取ったデータが正常か確認するための安全処理

        // コントローラーの入力を取得
        // float LS_X = -1 * msg->axes[0];
        // float LS_Y = msg->axes[1];
        // float RS_X = -1 * msg->axes[3];
        // float RS_Y = msg->axes[4];

        // bool CROSS = msg->buttons[0];
        // bool CIRCLE = msg->buttons[1];
        // bool TRIANGLE = msg->buttons[2];
        bool SQUARE = msg->buttons[3];

        bool LEFT = msg->axes[6] == 1.0;
        bool RIGHT = msg->axes[6] == -1.0;
        bool UP = msg->axes[7] == 1.0;
        bool DOWN = msg->axes[7] == -1.0;
        
        // bool L1 = msg->buttons[4];
        // bool R1 = msg->buttons[5];

        // float L2_DIGITAL = (-1 * msg->axes[2] + 1) / 2;
        // bool L2 = L2_DIGITAL > 0.5f;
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

        //再配置アーム移動
        // MD1：上下操作
        if (UP) {
            ctrlPkt_.setMD(MD1, 35);
        } else if (DOWN) {
            ctrlPkt_.setMD(MD1, -15);
        } else {
            ctrlPkt_.setMD(MD1, 0);
        }

        // MD2：左右操作
        if (LEFT) {
            ctrlPkt_.setMD(MD2, 50);
        } else if (RIGHT) {
            ctrlPkt_.setMD(MD2, -50);
        } else {
            ctrlPkt_.setMD(MD2, 0);
        }

        //吸着
        if (SQUARE) {
            ctrlPkt_.setMD(MD3, 250);//24V設定125、12Vの場合は250に変更
            ctrlPkt_.setTR(TR1, false);
        } else {
            ctrlPkt_.setTR(TR1, true);
            ctrlPkt_.setMD(MD3, 0);
        }

        /*
        if (L1 && CROSS) {
            ctrlPkt_.setServo(SERVO1, 90);
        }
        if (L1 && TRIANGLE) {
            ctrlPkt_.setServo(SERVO1, 0);
        }
        if (L1 && CIRCLE) {
            ctrlPkt_.setServo(SERVO1, 40);
        }

        // SERVO2：L1＋□で135度。R1＋上下はタイマーで少しずつ動かす。
        if (L1 && SQUARE) {
            servo2_angle_ = 135;
        }
        const int direction = static_cast<int>(UP) - static_cast<int>(DOWN);
        servo2_direction_ = (R1 && !L1) ? direction : 0;

        // SERVO3：L1＋上下を押した瞬間だけ90度動かす。
        const int step = L1 ? direction : 0;
        if (step != 0 && step != last_step_) {
            servo3_angle_ = std::clamp(servo3_angle_ + step * 90, 0, 270);
            ctrlPkt_.setServo(SERVO3, servo3_angle_);
        }
        last_step_ = step;

        // L2＋○、L2＋□は離したら停止
        ctrlPkt_.setTR(TR1, L2 && CIRCLE);
        ctrlPkt_.setMD(MD1, (L2 && SQUARE) ? 50 : 0);
        last_input_ = std::chrono::steady_clock::now();
        input_active_ = true;
        */

        // デバッグ用
        // RCLCPP_INFO(
        //     get_logger(),
        //     "ctrlPkt_[1-4]=[%d,%d,%d,%d], data_[9-12]=[%d,%d,%d,%d]",
        //     ctrlPkt_[1], ctrlPkt_[2], ctrlPkt_[3], ctrlPkt_[4],
        //     ctrlPkt_[9], ctrlPkt_[10], ctrlPkt_[11], ctrlPkt_[12]);

        // 配列操作ここまで
    }

    void stop_momentary_outputs() {
        input_active_ = false;
        servo2_direction_ = 0;
        last_step_ = 0;
        ctrlPkt_.setMD(MD1, 0);
        ctrlPkt_.setTR(TR1, false);
    }

    void publisher_timer_callback() {
        if (input_active_ && std::chrono::steady_clock::now() - last_input_
                                 > std::chrono::milliseconds(500)) {
            stop_momentary_outputs();
            RCLCPP_WARN(get_logger(), "/joy timeout: MD1=0 TR1=0, holding servo angles");
        }
        servo2_angle_ = std::clamp(
            servo2_angle_ + servo2_direction_ * 1, 0, 109);//[* 1] 20msごとに1度ずつ動かす、[0,109]の範囲に制限

        ctrlPkt_.setServo(SERVO2, servo2_angle_);

        std_msgs::msg::Int16MultiArray msg;
        msg.data = ctrlPkt_.toVector();
        if (msg.data.size() != TX16NUM) {
            RCLCPP_ERROR_THROTTLE(get_logger(), *get_clock(), 1000,
                                  "Unexpected TX size: %zu", msg.data.size());
            return;
        }
        publisher_->publish(msg);
    }

    void
    sensor_callback(
        const std_msgs::msg::Int16MultiArray::SharedPtr msg) {
        (void)msg;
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
    rclcpp::Subscription<std_msgs::msg::Int16>::SharedPtr dice_rotate_sub_;
    rclcpp::Subscription<std_msgs::msg::Int16>::SharedPtr dice_wrist_sub_;
    rclcpp::Subscription<std_msgs::msg::Int16>::SharedPtr dice_width_sub_;
    rclcpp::Publisher<std_msgs::msg::Int16MultiArray>::SharedPtr publisher_;
    rclcpp::Subscription<std_msgs::msg::Int16MultiArray>::SharedPtr sensor_sub_;
    rclcpp::TimerBase::SharedPtr timer_;

    PacketController ctrlPkt_;
    int servo2_angle_ = 0;
    int servo3_angle_ = 90;
    int servo2_direction_ = 0;
    int last_step_ = 0;
    bool input_active_ = false;
    std::chrono::steady_clock::time_point last_input_;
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