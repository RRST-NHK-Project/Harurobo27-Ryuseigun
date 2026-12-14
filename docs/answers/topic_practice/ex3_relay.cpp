// 演習3 解答例（topic_practice/src/ex3_relay.cpp に上書きすればそのまま動く）

#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

class Ex3Relay : public rclcpp::Node
{
public:
  Ex3Relay()
  : Node("ex3_relay")
  {
    // TODO(1) publisher を先に作る（コールバックの中で使うので）
    pub_ = this->create_publisher<std_msgs::msg::Int32>("count_doubled", 10);

    // TODO(2)
    sub_ = this->create_subscription<std_msgs::msg::Int32>(
      "count", 10,
      [this](const std_msgs::msg::Int32 & in) {
        // TODO(3)
        std_msgs::msg::Int32 out;
        out.data = in.data * 2;
        pub_->publish(out);
        RCLCPP_INFO(this->get_logger(), "受信 %d → 送信 %d", in.data, out.data);
      });
  }

private:
  rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr pub_;
  rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr sub_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Ex3Relay>());
  rclcpp::shutdown();
  return 0;
}
