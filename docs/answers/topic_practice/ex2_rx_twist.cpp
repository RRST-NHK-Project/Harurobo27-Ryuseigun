// 演習2 解答例（topic_practice/src/ex2_rx_twist.cpp に上書きすればそのまま動く）

#include <cmath>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

class Ex2RxTwist : public rclcpp::Node
{
public:
  Ex2RxTwist()
  : Node("ex2_rx_twist")
  {
    // TODO(1)
    sub_ = this->create_subscription<geometry_msgs::msg::Twist>(
      "cmd_vel", 10,
      [this](const geometry_msgs::msg::Twist & msg) {on_twist(msg);});

    RCLCPP_INFO(this->get_logger(), "cmd_vel の受信待ち...");
  }

private:
  void on_twist(const geometry_msgs::msg::Twist & msg)
  {
    // TODO(2)
    const double v = msg.linear.x;
    const double w = msg.angular.z;

    std::string dir;
    if (v > 0.0) {
      dir = "前進";
    } else if (v < 0.0) {
      dir = "後退";
    } else {
      dir = "停止";
    }

    if (std::abs(w) < 1e-6) {
      RCLCPP_INFO(this->get_logger(), "受信(rx): %s v=%.2f 直進", dir.c_str(), v);
    } else {
      RCLCPP_INFO(
        this->get_logger(), "受信(rx): %s v=%.2f w=%.2f 旋回半径 r=%.2f m",
        dir.c_str(), v, w, v / w);
    }
  }

  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Ex2RxTwist>());
  rclcpp::shutdown();
  return 0;
}
