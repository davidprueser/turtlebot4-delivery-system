#include "prototype_turtlebot/dock_action.hpp"

DockAction::DockAction(const std::string& name,
                       const NodeConfig& conf,
                       const RosNodeParams& params)
  : RosActionNode<Dock>(name, conf, params)
{}

PortsList DockAction::providedPorts()
{
  return providedBasicPorts({
  InputPort<std::string>("namespace", "default", "Namespace of the robot for docking action")
  });
}

bool DockAction::setGoal(RosActionNode::Goal& goal)
{
  auto node = node_.lock();
  if (!node) {
    RCLCPP_ERROR(rclcpp::get_logger("DockAction"), "Dock server is not available.");
    return false;
  }
  return true; 
}

NodeStatus DockAction::tick()
{
    auto node = node_.lock();
    if (!node)
    {
        RCLCPP_ERROR(rclcpp::get_logger("DockAction"), "ROS node is not available.");
        return BT::NodeStatus::FAILURE;
    }
  if (!action_initialized_)
  {
    auto ns_expected = getInput<std::string>("namespace");
    if (!ns_expected)
    {
        RCLCPP_ERROR(node->get_logger(), "DockAction Missing input: robot_namespace");
        return BT::NodeStatus::FAILURE;
    }
    std::string robot_namespace = ns_expected.value();
    std::string full_topic = "/" + robot_namespace + "/dock";
    this->setActionName(full_topic);
    action_initialized_ = true;

    auto node = node_.lock();
    if (node)
    {
      RCLCPP_INFO(node->get_logger(), "Initialized Dock action connection.");
    }
  }

  return RosActionNode<Dock>::tick();
}

NodeStatus DockAction::onResultReceived(const WrappedResult& wr)
{
  auto node = node_.lock();
  if (!node) {
    throw std::runtime_error("DockAction: Failed to lock ROS node.");
  }

  if (wr.code == rclcpp_action::ResultCode::SUCCEEDED)
  {
    RCLCPP_INFO(node->get_logger(), "Docking succeeded.");
    return NodeStatus::SUCCESS;
  }
  else
  {
    RCLCPP_WARN(node->get_logger(), "Docking failed.");
    return NodeStatus::FAILURE;
  }
}

NodeStatus DockAction::onFailure(ActionNodeErrorCode error)
{
  auto node = node_.lock();
  if (node)
  {
    RCLCPP_ERROR(node->get_logger(), "Dock action failed with error code: %d", error);
  }
  return NodeStatus::FAILURE;
}

NodeStatus DockAction::onFeedback(const std::shared_ptr<const Feedback> feedback)
{
  auto node = node_.lock();
  if (node)
  {
    RCLCPP_INFO(node->get_logger(), "Docking in progress...");
  }
  return NodeStatus::RUNNING;
}
