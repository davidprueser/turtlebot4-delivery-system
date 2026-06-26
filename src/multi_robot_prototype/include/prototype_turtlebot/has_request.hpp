#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_cpp/condition_node.h>
#include <geometry_msgs/msg/point.hpp>
#include <behaviortree_cpp/action_node.h>
#include <rclcpp/rclcpp.hpp>
#include "std_msgs/msg/string.hpp"
#include <rclcpp/qos.hpp>
#include <optional>

using namespace BT;

#include <mutex>
#include <string>

class RequestAction : public BT::StatefulActionNode
{
public:
    RequestAction(const std::string& name,
                  const BT::NodeConfiguration& config,
                  const rclcpp::Node::SharedPtr& node);

    static BT::PortsList providedPorts();

    BT::NodeStatus onStart() override;
    BT::NodeStatus onRunning() override;
    void onHalted() override;

private:
    void callback(const geometry_msgs::msg::Point::SharedPtr msg);

    rclcpp::Node::SharedPtr node_;
    rclcpp::Subscription<geometry_msgs::msg::Point>::SharedPtr sub_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr pub_;

    std::mutex mutex_;
    geometry_msgs::msg::Point last_point_;
    bool message_received_;
    std::string ns_;
};
