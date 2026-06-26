#pragma once

#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_cpp/action_node.h>
#include <rclcpp/rclcpp.hpp>
#include "std_msgs/msg/bool.hpp"
#include <chrono>
#include <mutex>

using namespace BT;

class WaitForVerification : public BT::StatefulActionNode
{
public:
    WaitForVerification(const std::string& name,
                  const BT::NodeConfiguration& config,
                  const rclcpp::Node::SharedPtr& node);

    static BT::PortsList providedPorts();
    BT::NodeStatus onStart() override;
    BT::NodeStatus onRunning() override;
    void onHalted() override;

private:
    void callback(const std_msgs::msg::Bool::SharedPtr msg);

    rclcpp::Node::SharedPtr node_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_;

    std::mutex mutex_;
    bool message_received_ = false;
    std_msgs::msg::Bool last_message_;
    std::string topic_name_;
    std::chrono::steady_clock::time_point start_time_;
    static constexpr std::chrono::minutes timeout_{10};
};
