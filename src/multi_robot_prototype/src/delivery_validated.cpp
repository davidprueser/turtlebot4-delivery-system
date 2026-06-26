#include "prototype_turtlebot/delivery_validated.hpp"
#include <geometry_msgs/msg/point.hpp>
#include <rclcpp/rclcpp.hpp>
#include <cmath>
#include <mutex>

DeliveryValidation::DeliveryValidation(const std::string& name,
                             const BT::NodeConfiguration& config,
                             const rclcpp::Node::SharedPtr& node)
    : BT::StatefulActionNode(name, config), node_(node), message_received_(false)
{
    sub_ = node_->create_subscription<std_msgs::msg::Bool>(
        "/receiver_validation",
        rclcpp::QoS(10).reliable(),
        std::bind(&DeliveryValidation::callback, this, std::placeholders::_1));
   
        //Completion publisher
    /*
    completion_pub_ = node_->create_publisher<multi_robot_prototype::msg::TaskCompletion>(
    "/task_completion",10)
    */
}

BT::PortsList DeliveryValidation::providedPorts()
{
    return {};
    /*
    return {
        BT::InputPort<std::string>("task_id", "Id of the current task")
    };*/
}

BT::NodeStatus DeliveryValidation::onStart()
{
    std::lock_guard<std::mutex> lock(mutex_);
    /*
    if(!getInput("task_id"), current_task_id_) {
        RCLCPP_ERROR(node->get_logger(), "Missing task_id input");
        return BT::NodeStatus::FAILURE;
    }*/
    message_received_ = false;
    RCLCPP_INFO(node_->get_logger(), "Waiting for delivery validation.");
    return BT::NodeStatus::RUNNING;
}

BT::NodeStatus DeliveryValidation::onRunning()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (message_received_ ) //&& current_task_id_
    {
        //auto completion_msg = multi_robot_prototype::msg::TaskCompletion();
        //completion_msg.task_id = current_task_id_.value();
        //completion_pub_->publish(completion_msg);
        RCLCPP_INFO(node_->get_logger(), "Delivery validated.");
        return BT::NodeStatus::SUCCESS;
    }
    return BT::NodeStatus::RUNNING;
}

void DeliveryValidation::onHalted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    message_received_ = false;
}

void DeliveryValidation::callback(const std_msgs::msg::Bool::SharedPtr msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    last_point_ = *msg;
    if (msg->data) {
        message_received_ = true;
    }
}