#pragma once

#include <nav2_msgs/action/navigate_to_pose.hpp>
#include <behaviortree_ros2/bt_action_node.hpp>

using namespace BT;

class NavigateToPoseAction : public BT::StatefulActionNode
{
public:
  using NavigateToPose = nav2_msgs::action::NavigateToPose;
  using GoalHandleNavigateToPose = rclcpp_action::ClientGoalHandle<NavigateToPose>;

  NavigateToPoseAction(const std::string & name, const BT::NodeConfiguration & config,
  const rclcpp::Node::SharedPtr & node);

  static BT::PortsList providedPorts();

  BT::NodeStatus onStart() override;
  BT::NodeStatus onRunning() override;
  void onHalted() override;

private:
  rclcpp::Node::SharedPtr node_;
  rclcpp_action::Client<NavigateToPose>::SharedPtr client_ptr_;
  std::shared_future<GoalHandleNavigateToPose::SharedPtr> goal_handle_future_;

  bool result_received_ = false;
  rclcpp_action::ResultCode result_code_;

  void goal_response_callback(GoalHandleNavigateToPose::SharedPtr goal_handle);
  void feedback_callback(
    GoalHandleNavigateToPose::SharedPtr,
    const std::shared_ptr<const NavigateToPose::Feedback> feedback);
  void result_callback(const GoalHandleNavigateToPose::WrappedResult & result);
};

//class CheckAndNavigateAction : public RosActionNode<nav2_msgs::action::NavigateToPose>
//{
//public:
//  using NavigateToPose = nav2_msgs::action::NavigateToPose;
//
//  CheckAndNavigateAction(const std::string& name,
//                         const NodeConfig& conf,
//                         const RosNodeParams& params);
//
//  static PortsList providedPorts();
//
//  bool setGoal(RosActionNode::Goal& goal) override;
//
//  NodeStatus onResultReceived(const WrappedResult& wr) override;
//  NodeStatus onFailure(ActionNodeErrorCode error) override;
//  NodeStatus onFeedback(const std::shared_ptr<const Feedback> feedback) override;
//};
