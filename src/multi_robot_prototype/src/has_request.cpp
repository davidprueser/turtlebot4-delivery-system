#include "prototype_turtlebot/has_request.hpp"
#include <geometry_msgs/msg/point.hpp>
#include <rclcpp/rclcpp.hpp>
#include <cmath>
#include <mutex>

RequestAction::RequestAction(const std::string& name,
                             const BT::NodeConfiguration& config,
                             const rclcpp::Node::SharedPtr& node)
    : BT::StatefulActionNode(name, config), node_(node), message_received_(false), ns_("default")
{
}

BT::PortsList RequestAction::providedPorts()
{
    return {
        BT::InputPort<std::string>("namespace",  "default", "Robot namespace"),
        BT::OutputPort<double>("x"),
        BT::OutputPort<double>("y"),
        BT::OutputPort<double>("yaw")
    };
}

// Test of Task Allocation
/*
BT::NodeStatus RequestAction::onRunning() {
    std::lock_guard<std::mutex> lock(mutex_);
    if(message_received_) {
        // Get task from TaskManager
        auto task = getInput<Task>("current_task");
        if(task) {
            setOutput("x", task.value().sender.x);
            setOutput("y", task.value().sender.y);
            setOutput("yaw", 0.0);
            return BT::NodeStatus::SUCCESS;
        }
    }
    return BT::NodeStatus::RUNNING;
}*/

BT::NodeStatus RequestAction::onStart()
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (!getInput("namespace", ns_))
    {
        RCLCPP_ERROR(node_->get_logger(), "RequestAction: missing 'namespace' input.");
        return BT::NodeStatus::FAILURE;
    }

    std::string topic_sub = "/sender_location";

    sub_ = node_->create_subscription<geometry_msgs::msg::Point>(
        topic_sub,
        rclcpp::QoS(10).reliable(),
        std::bind(&RequestAction::callback, this, std::placeholders::_1));

    message_received_ = false;
    RCLCPP_INFO(node_->get_logger(), "[%s] Waiting for sender location", ns_.c_str());

    return BT::NodeStatus::RUNNING;
}

BT::NodeStatus RequestAction::onRunning()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (message_received_)
    {
        setOutput("x", last_point_.x);
        setOutput("y", last_point_.y);
        setOutput("yaw", 0.0);

        RCLCPP_INFO(node_->get_logger(), "[%s] Received sender location: x=%.2f, y=%.2f", ns_.c_str(), last_point_.x, last_point_.y);
        return BT::NodeStatus::SUCCESS;
    }
    return BT::NodeStatus::RUNNING;
}

void RequestAction::onHalted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    message_received_ = false;
}

void RequestAction::callback(const geometry_msgs::msg::Point::SharedPtr msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    last_point_ = *msg;
    message_received_ = true;
}
