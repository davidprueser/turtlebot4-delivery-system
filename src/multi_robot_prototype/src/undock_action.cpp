#include "prototype_turtlebot/undock_action.hpp"

UndockAction::UndockAction(const std::string& name,
                       const NodeConfig& conf,
                       const RosNodeParams& params)
  : RosActionNode<Undock>(name, conf, params)
{}

PortsList UndockAction::providedPorts()
{
  return providedBasicPorts({
  InputPort<std::string>("namespace", "default", "Namespace of the robot for undocking action")});

}

bool UndockAction::setGoal(RosActionNode::Goal& goal)
{
  auto node = node_.lock();
  if (!node) {
    RCLCPP_ERROR(rclcpp::get_logger("UndockAction"), "Undock server is not available.");
    return false;
  }
  return true; 
}

NodeStatus UndockAction::tick()
{
    auto node = node_.lock();
    if (!node)
    {
        RCLCPP_ERROR(rclcpp::get_logger("UndockAction"), "ROS node is not available.");
        return BT::NodeStatus::FAILURE;
    }
      if (!action_initialized_)
      {
        auto ns_expected = getInput<std::string>("namespace");
        if (!ns_expected)
        {
            RCLCPP_ERROR(node->get_logger(), "UndockAction Missing input: robot_namespace");
            return BT::NodeStatus::FAILURE;
        }
        std::string robot_namespace = ns_expected.value();
        std::string full_topic = "/" + robot_namespace + "/undock";
        this->setActionName(full_topic);
        action_initialized_ = true;

        auto node = node_.lock();
        if (node)
        {
          RCLCPP_INFO(node->get_logger(), "Initialized Undock action connection.");
        }
  }

  return RosActionNode<Undock>::tick();
}

NodeStatus UndockAction::onResultReceived(const WrappedResult& wr)
{
  auto node = node_.lock();
  if (!node) {
    throw std::runtime_error("UndockAction: Failed to lock ROS node.");
  }

  if (wr.code == rclcpp_action::ResultCode::SUCCEEDED)
  {
    RCLCPP_INFO(node->get_logger(), "Undocking succeeded.");
    return NodeStatus::SUCCESS;
  }
  else
  {
    RCLCPP_WARN(node->get_logger(), "Undocking failed.");
    return NodeStatus::FAILURE;
  }
}

NodeStatus UndockAction::onFailure(ActionNodeErrorCode error)
{
  auto node = node_.lock();
  if (node)
  {
    RCLCPP_ERROR(node->get_logger(), "Undock action failed with error code: %d", error);
  }
  return NodeStatus::FAILURE;
}

NodeStatus UndockAction::onFeedback(const std::shared_ptr<const Feedback> feedback)
{
  auto node = node_.lock();
  if (node)
  {
    RCLCPP_INFO(node->get_logger(), "Undocking in progress...");
  }
  return NodeStatus::RUNNING;
}
