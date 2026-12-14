#include <cstdint>
#include <memory>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int16_multi_array.hpp"

class MotionNode : public rclcpp::Node {
public:
    MotionNode()
        : Node("motion_node") {

        

        // サイコロノードから受け取る
        saikoro_sub_ =
            this->create_subscription<std_msgs::msg::Int16MultiArray>(
                "saikoro_command", 10,
                [this](
                    const std_msgs::msg::Int16MultiArray::SharedPtr msg) {
                    saikoro_callback(msg);
                });
                
        // 射出ノードから受け取る
        syasyutu_sub_ =
            this->create_subscription<std_msgs::msg::Int16MultiArray>(
                "syasyutu_command", 10,
                [this](
                    const std_msgs::msg::Int16MultiArray::SharedPtr msg) {
                    syasyutu_callback(msg);
                });        
        
        // 回収 ノードから受け取る
        kaisyu_sub_ =
            this->create_subscription<std_msgs::msg::Int16MultiArray>(
                "kaisyu_command", 10,
                [this](
                    const std_msgs::msg::Int16MultiArray::SharedPtr msg) {
                    kaisyu_callback(msg);
                });        
        // 装填 ノードから受け取る

        // 再配置 ノードから受け取る
        

        // serial_bridgeへ送る
        // トピック名はserial_tx_1, serial_tx_2, ,,,
        publisher_3_=
            this->create_publisher<std_msgs::msg::Int16MultiArray>(
                "serial_tx_3", 10);

        publisher_1_=
            this->create_publisher<std_msgs::msg::Int16MultiArray>(
                "serial_tx_1", 10);           

        // figletを使ってノード名を表示（ターミナルにデカイ文字でノード名がでるやつ）        
        RCLCPP_INFO(
            get_logger(),
            "motion_node started: syasyutu_command -> serial_tx_1");

        RCLCPP_INFO(
            get_logger(),
            "motion_node started: saikoro_command -> serial_tx_1");  

        RCLCPP_INFO(
            get_logger(),
            "motion_node started: kaisyu_command -> serial_tx_3");          


        }

private:
    // クラスのメンバ：ノード作成時に一度だけゼロで初期化する
    // コールバックが終了しても値を保持する
    std::vector<int16_t> final_data_ = std::vector<int16_t>(24, 0);

    // 差出callback関数
    void syasyutu_callback(
        const std_msgs::msg::Int16MultiArray::SharedPtr msg) {

        // data[1]がsyasyutu_commandのR2の値を受け取る
        
        if (msg->data.size() < 2) {
            return;
        }
        final_data_[1] = msg->data[1];
        publlish_final_data();
      }
      
    // saikoro_commandを受信するたびに呼ばれる
    // サイコロcallback関数
    void saikoro_callback(
      const std_msgs::msg::Int16MultiArray::SharedPtr msg) {      
       
        if (msg->data.size() < 3) {
            return;
        }
        final_data_[2] = msg->data[2];
        publlish_final_data();
      }
        
    // 回収callback関数

     void kaisyu_callback(
      const std_msgs::msg::Int16MultiArray::SharedPtr msg) {      
       
        if (msg->data.size() < 11) {
            return;
        }
        final_data_[10] = msg->data[10];
        publlish_final_data();
      }
    // 装填callback関数

    // 再配置callback関数

    //
    // 配列をまとめて再代入
    void publlish_final_data() {   
        // 最終配列を送信用メッセージにコピーする
        std_msgs::msg::Int16MultiArray output;  
        output.data = final_data_;

        // serial_tx_3へ送る
        publisher_3_->publish(output);

        // serial_tx_1へ送る
        publisher_1_->publish(output);
    }

    rclcpp::Publisher<
        std_msgs::msg::Int16MultiArray>::SharedPtr publisher_3_;

rclcpp::Publisher<
    std_msgs::msg::Int16MultiArray>::SharedPtr publisher_1_;    

// サイコロから受信するための変数
rclcpp::Subscription<
    std_msgs::msg::Int16MultiArray>::SharedPtr saikoro_sub_;

// 射出から受信するための変数
rclcpp::Subscription<
    std_msgs::msg::Int16MultiArray>::SharedPtr syasyutu_sub_;

// 回収から受信するための変数
rclcpp::Subscription<
    std_msgs::msg::Int16MultiArray>::SharedPtr kaisyu_sub_;
// 装填から受信するための変数

// 再配置から受信するための変数 

};

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<MotionNode>());
    rclcpp::shutdown();
    return 0;
}