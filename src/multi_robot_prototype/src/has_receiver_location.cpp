#include "prototype_turtlebot/has_receiver_location.hpp"
#include <geometry_msgs/msg/point.hpp>
#include <rclcpp/rclcpp.hpp>
#include <cmath>
#include <mutex>

ReceiverAction::ReceiverAction(const std::string& name,
                               const BT::NodeConfiguration& config,
                               const rclcpp::Node::SharedPtr& node)
    : BT::StatefulActionNode(name, config), node_(node), message_received_(false)
{
}

BT::PortsList ReceiverAction::providedPorts()
{
    return {
        BT::OutputPort<double>("x"),
        BT::OutputPort<double>("y"),
        BT::OutputPort<double>("yaw")
    };
}

BT::NodeStatus ReceiverAction::onStart()
{
    std::lock_guard<std::mutex> lock(mutex_);

    std::string topic = "/receiver_location";
    sub_ = node_->create_subscription<geometry_msgs::msg::Point>(
        topic,
        rclcpp::QoS(10).reliable(),
        std::bind(&ReceiverAction::callback, this, std::placeholders::_1));

    message_received_ = false;
    RCLCPP_INFO(node_->get_logger(), "ReceiverAction started, waiting for package receiver location.");
    return BT::NodeStatus::RUNNING;
}

BT::NodeStatus ReceiverAction::onRunning()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (message_received_)
    {
        setOutput("x", last_point_.x);
        setOutput("y", last_point_.y);
        setOutput("yaw", 0.0);  // yaw is not used here, so just zero

        RCLCPP_INFO(node_->get_logger(),
                    "Received receiver location: x=%.2f, y=%.2f",
                    last_point_.x, last_point_.y);
        return BT::NodeStatus::SUCCESS;
    }
    return BT::NodeStatus::RUNNING;
}

void ReceiverAction::onHalted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    message_received_ = false;
}

void ReceiverAction::callback(const geometry_msgs::msg::Point::SharedPtr msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    last_point_ = *msg;
    message_received_ = true;
}
