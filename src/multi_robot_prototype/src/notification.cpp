#include "prototype_turtlebot/notification.hpp"
#include <geometry_msgs/msg/point.hpp>
#include <rclcpp/rclcpp.hpp>
#include <cmath>
#include <mutex>

Notification::Notification(const std::string& name,
                             const BT::NodeConfiguration& config,
                             const rclcpp::Node::SharedPtr& node)
    : BT::SyncActionNode(name, config), node_(node)
{
    sender_pub_   = node_->create_publisher<std_msgs::msg::String>("/sender_notification",   10);
    receiver_pub_ = node_->create_publisher<std_msgs::msg::String>("/receiver_notification", 10);
    ui_pub_       = node_->create_publisher<std_msgs::msg::String>("/ui/notification",       10);
}

BT::PortsList Notification::providedPorts()
{
    return {
		BT::InputPort<std::string>("namespace", "default", "Namespace of this robot"),
        BT::InputPort<std::string>("reason", "navigation_failure", "Reason why delivery failed.")
    };
}

BT::NodeStatus Notification::tick()
{
    std::string reason;
    getInput("reason", reason);

    std_msgs::msg::String msg;
    msg.data = "Delivery failed: " + reason;

    sender_pub_->publish(msg);
    receiver_pub_->publish(msg);
    ui_pub_->publish(msg);

    RCLCPP_INFO(node_->get_logger(), "[Notification] Notifications sent (%s)",
        msg.data.c_str());
    return BT::NodeStatus::SUCCESS;
}