#include "prototype_turtlebot/check_condition.hpp"

CheckCondition::CheckCondition(const std::string& name,
                                 const NodeConfiguration& config,
                                 const rclcpp::Node::SharedPtr& ros_node)
  : BT::ConditionNode(name, config), node_(ros_node), subscribed_(false)
{
  last_msg_time_ = node_->get_clock()->now();
}

BT::PortsList CheckCondition::providedPorts()
{
  return {BT::InputPort<std::string>("topic_name")};
}

BT::NodeStatus CheckCondition::tick()
{
  std::string topic;
  if (!getInput("topic_name", topic))
  {
    throw BT::RuntimeError("Missing required input [topic_name]");
  }

  if (!subscribed_ || topic != current_topic_)
  {
    current_topic_ = topic;
    topic_sub_ = node_->create_subscription<std_msgs::msg::String>(
      topic,
      rclcpp::QoS(10).best_effort(),
      std::bind(&CheckCondition::topicCallback, this, std::placeholders::_1));

    RCLCPP_INFO(node_->get_logger(), "Subscribed to topic: %s", topic.c_str());
    subscribed_ = true;
  }

  auto now = node_->get_clock()->now();
  auto elapsed = now - last_msg_time_;
  constexpr double timeout_sec = 1.0;

  if (elapsed.seconds() < timeout_sec)
  {
    RCLCPP_DEBUG(node_->get_logger(), "Topic %s is active", current_topic_.c_str());
    return BT::NodeStatus::SUCCESS;
  }
  else
  {
    RCLCPP_DEBUG(node_->get_logger(), "Topic %s is inactive", current_topic_.c_str());
    return BT::NodeStatus::FAILURE;
  }
}

void CheckCondition::topicCallback(const std_msgs::msg::String::SharedPtr msg)
{
  last_msg_time_ = node_->get_clock()->now();
}