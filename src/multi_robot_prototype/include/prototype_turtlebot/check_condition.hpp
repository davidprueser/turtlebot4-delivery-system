#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_cpp/condition_node.h>
#include <rclcpp/rclcpp.hpp>
#include "irobot_create_msgs/msg/dock_status.hpp"
#include "std_msgs/msg/string.hpp"
#include <rclcpp/qos.hpp>
#include <optional>

using namespace BT;

class CheckCondition : public ConditionNode
{
public:
  CheckCondition(const std::string& name,
                  const NodeConfiguration& config,
                  const rclcpp::Node::SharedPtr& ros_node);

  // Ports for the CheckDockStatus node are defined here
  static PortsList providedPorts();

  // tick is triggered when the node is executed. It should return appropriate status
  NodeStatus tick() override;

private:
  void topicCallback(const std_msgs::msg::String::SharedPtr msg);

  // Other member variables
  rclcpp::Node::SharedPtr node_;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr topic_sub_;

  rclcpp::Time last_msg_time_;
  std::string current_topic_;
  bool subscribed_;
};