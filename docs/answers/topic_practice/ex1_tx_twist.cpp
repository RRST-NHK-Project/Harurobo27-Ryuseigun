// 演習1 解答例（topic_practice/src/ex1_tx_twist.cpp に上書きすればそのまま動く）

#include <chrono>
#include <cmath>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

using namespace std::chrono_literals;

class Ex1TxTwist : public rclcpp::Node
{
public:
  Ex1TxTwist()
  : Node("ex1_tx_twist")
  {
    // TODO(1)
    pub_ = this->create_publisher<geometry_msgs::msg::Twist>("cmd_vel", 10);

    timer_ = this->create_wall_timer(
      100ms,
      [this]() {
        t_ += 0.1;
        geometry_msgs::msg::Twist msg;

        // TODO(2)
        msg.linear.x = 0.5 * std::sin(t_);
        msg.angular.z = 0.3;

        // TODO(3)
        pub_->publish(msg);

        RCLCPP_INFO(
          this->get_logger(), "送信(tx): linear.x=%.2f angular.z=%.2f",
          msg.linear.x, msg.angular.z);
      });
  }

private:
  // TODO(1')
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  double t_ = 0.0;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Ex1TxTwist>());
  rclcpp::shutdown();
  return 0;
}
