#include "prototype_turtlebot/dock_status.hpp"

CheckDockStatus::CheckDockStatus(const std::string& name,
                                 const NodeConfiguration& config,
                                 const rclcpp::Node::SharedPtr& ros_node)
  : ConditionNode(name, config), node_(ros_node), ns_("default")
{
}

PortsList CheckDockStatus::providedPorts()
{
  return {
    BT::InputPort<std::string>("namespace",  "default", "Robot namespace"),
};
}

NodeStatus CheckDockStatus::tick()
{
  if (!getInput("namespace", ns_))
  {
    RCLCPP_ERROR(node_->get_logger(), "DockAction: missing 'namespace' input.");
    return BT::NodeStatus::FAILURE;
  }

  std::string topic_sub = "/" + ns_ + "/dock_status";

  dock_sub_ = node_->create_subscription<irobot_create_msgs::msg::DockStatus>(
      topic_sub,
      rclcpp::QoS(10).best_effort(),
      std::bind(&CheckDockStatus::dockCallback, this, std::placeholders::_1));

  if (!dock_status_.has_value())
  {
    RCLCPP_WARN(node_->get_logger(), "Dock status not available yet.");
    return NodeStatus::RUNNING;
  }
  else if(dock_status_ == true)
  {
    RCLCPP_INFO(node_->get_logger(), "Docking status: True");
    return NodeStatus::SUCCESS;
  }
  else if(dock_status_ == false)
  {
    RCLCPP_INFO(node_->get_logger(), "Docking status: False");
    return NodeStatus::FAILURE;
  }
}

void CheckDockStatus::dockCallback(const irobot_create_msgs::msg::DockStatus::SharedPtr msg)
{
  dock_status_ = msg->is_docked;
}
