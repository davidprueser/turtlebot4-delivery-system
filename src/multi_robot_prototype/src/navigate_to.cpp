#include "prototype_turtlebot/navigate_to.hpp"
#include "rclcpp/logging.hpp"

NavigateToPoseAction::NavigateToPoseAction(const std::string& name,
                                               const NodeConfig& conf,
                                               const rclcpp::Node::SharedPtr& node)

  : StatefulActionNode(name, conf), node_(node)
{
}

PortsList NavigateToPoseAction::providedPorts()
{
  return {
    InputPort<std::string>("namespace", "default", "Namespace of the robot for navigation action"),
    InputPort<double>("x"),
    InputPort<double>("y"),
    InputPort<double>("yaw", 0.0, "Default yaw angle in radians")
  };
}

BT::NodeStatus NavigateToPoseAction::onStart()
{
    if (!node_) {
        RCLCPP_ERROR(node_->get_logger(), "NavigateToPoseAction: Node is not initialized");
        return BT::NodeStatus::FAILURE;
    }
    auto ns_expected = getInput<std::string>("namespace");
    if (!ns_expected) {
        RCLCPP_ERROR(node_->get_logger(), "NavigateToPoseAction: missing 'namespace' input.");
        return BT::NodeStatus::FAILURE;
    }
    std::string robot_namespace = ns_expected.value();
    std::string full_topic = "/" + robot_namespace + "/navigate_to_pose";

    client_ptr_ = rclcpp_action::create_client<NavigateToPose>(node_, full_topic);
    RCLCPP_INFO(node_->get_logger(), "NavigateToPoseAction started");
    if (!client_ptr_->wait_for_action_server(std::chrono::seconds(5))) {
        RCLCPP_ERROR(node_->get_logger(), "NavigateToPose action server not available");
        return BT::NodeStatus::FAILURE;
    }

  double x, y, yaw;

  if (!getInput("x", x) || !getInput("y", y) || !getInput("yaw", yaw)) {
    throw BT::RuntimeError("NavigateToPoseAction: missing required inputs [x, y, yaw]");
  }

  geometry_msgs::msg::PoseStamped goal_pose;
  goal_pose.header.frame_id = "map";
  goal_pose.header.stamp = node_->now();

  goal_pose.pose.position.x = x;
  goal_pose.pose.position.y = y;
  goal_pose.pose.position.z = 0.0;

  // manual quaternion from yaw
  double half_yaw = yaw * 0.5;
  goal_pose.pose.orientation.x = 0.0;
  goal_pose.pose.orientation.y = 0.0;
  goal_pose.pose.orientation.z = std::sin(half_yaw);
  goal_pose.pose.orientation.w = std::cos(half_yaw);

  NavigateToPose::Goal nav_goal;
  nav_goal.pose = goal_pose;

  auto send_goal_options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();
  send_goal_options.goal_response_callback =
    std::bind(&NavigateToPoseAction::goal_response_callback, this, std::placeholders::_1);
  send_goal_options.feedback_callback =
    std::bind(&NavigateToPoseAction::feedback_callback, this, std::placeholders::_1, std::placeholders::_2);
  send_goal_options.result_callback =
    std::bind(&NavigateToPoseAction::result_callback, this, std::placeholders::_1);

  goal_handle_future_ = client_ptr_->async_send_goal(nav_goal, send_goal_options);

  return BT::NodeStatus::RUNNING;
}

BT::NodeStatus NavigateToPoseAction::onRunning()
{
    if (!goal_handle_future_.valid()) {
      return BT::NodeStatus::FAILURE;
    }

    if (goal_handle_future_.wait_for(std::chrono::seconds(0)) == std::future_status::timeout) {
      return BT::NodeStatus::RUNNING;
    }

    auto goal_handle = goal_handle_future_.get();

    if (!goal_handle) {
      RCLCPP_ERROR(node_->get_logger(), "Goal was rejected by server");
      return BT::NodeStatus::FAILURE;
    }

    if (result_received_) {
        RCLCPP_INFO(node_->get_logger(), "Result received, processing...");
      if (result_code_ == rclcpp_action::ResultCode::SUCCEEDED) {
        RCLCPP_INFO(node_->get_logger(), "Navigation succeeded");
        return BT::NodeStatus::SUCCESS;
      } else {
        return BT::NodeStatus::FAILURE;
      }
    }
    return BT::NodeStatus::RUNNING;
}

void NavigateToPoseAction::onHalted()
{
    if (goal_handle_future_.valid()) {
      auto goal_handle = goal_handle_future_.get();
      if (goal_handle && !result_received_) {
        client_ptr_->async_cancel_goal(goal_handle);
      }
    }
}

void NavigateToPoseAction::goal_response_callback(GoalHandleNavigateToPose::SharedPtr goal_handle)
{
    if (!goal_handle) {
      RCLCPP_ERROR(node_->get_logger(), "Goal was rejected by server");
    } else {
      RCLCPP_INFO(node_->get_logger(), "Goal accepted by server");
    }
}

void NavigateToPoseAction::feedback_callback(GoalHandleNavigateToPose::SharedPtr, const std::shared_ptr<const NavigateToPose::Feedback> feedback)
{
}

void NavigateToPoseAction::result_callback(const GoalHandleNavigateToPose::WrappedResult & result)
{
    result_received_ = true;
    result_code_ = result.code;

    switch (result.code) {
      case rclcpp_action::ResultCode::SUCCEEDED:
        RCLCPP_INFO(node_->get_logger(), "Navigation succeeded");
        break;
      case rclcpp_action::ResultCode::ABORTED:
        RCLCPP_ERROR(node_->get_logger(), "Navigation aborted");
        break;
      case rclcpp_action::ResultCode::CANCELED:
        RCLCPP_WARN(node_->get_logger(), "Navigation canceled");
        break;
      default:
        RCLCPP_ERROR(node_->get_logger(), "Unknown result code");
        break;
    }
}

//bool CheckAndNavigateAction::setGoal(RosActionNode::Goal& goal)
//{
//  auto node = node_.lock();
//  if (!node) {
//    RCLCPP_ERROR(rclcpp::get_logger("CheckAndNavigateAction"), "ROS node not available.");
//    return false;
//  }
//
//  double x, y, yaw;
//  if (!getInput("goal_x", x) || !getInput("goal_y", y) || !getInput("goal_yaw", yaw)) {
//    RCLCPP_ERROR(node->get_logger(), "Missing goal input(s).");
//    return false;
//  }
//
////  goal.pose.header.frame_id = "map";
////  goal.pose.header.stamp = rclcpp::Time(0);
//
//  goal.pose.pose.position.x = x;
//  goal.pose.pose.position.y = y;
//
////  double half_yaw = yaw / 2.0;
////  goal.pose.pose.orientation.x = 0.0;
////  goal.pose.pose.orientation.y = 0.0;
////  goal.pose.pose.orientation.z = std::sin(half_yaw);
////  goal.pose.pose.orientation.w = std::cos(half_yaw);
//
//  RCLCPP_INFO(node->get_logger(), "Sending goal to (%.2f, %.2f, %.2f rad)", x, y, yaw);
//  return true;
//}
//NodeStatus CheckAndNavigateAction::onResultReceived(const WrappedResult& wr)
//{
//  auto node = node_.lock();
//  if (!node) {
//    throw std::runtime_error("Failed to lock node.");
//  }
//
//  if (wr.code == rclcpp_action::ResultCode::SUCCEEDED)
//  {
//    RCLCPP_INFO(node->get_logger(), "Navigation succeeded.");
//    return NodeStatus::SUCCESS;
//  }
//  else
//  {
//    RCLCPP_WARN(node->get_logger(), "Navigation failed.");
//    return NodeStatus::FAILURE;
//  }
//}
//
//NodeStatus CheckAndNavigateAction::onFailure(ActionNodeErrorCode error)
//{
//  auto node = node_.lock();
//  if (node)
//  {
//    RCLCPP_ERROR(node->get_logger(), "Navigation action failed with error code: %d", error);
//  }
//  return NodeStatus::SUCCESS;
//}
//
//NodeStatus CheckAndNavigateAction::onFeedback(const std::shared_ptr<const Feedback> feedback)
//{
//  auto node = node_.lock();
//  if (node)
//  {
//    RCLCPP_INFO(node->get_logger(), "Distance remaining: %.2f", feedback->distance_remaining);
//  }
//  return NodeStatus::RUNNING;
//}
