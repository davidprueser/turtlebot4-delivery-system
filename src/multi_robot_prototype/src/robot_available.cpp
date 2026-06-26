#include "prototype_turtlebot/robot_available.hpp"
#include <std_msgs/msg/string.hpp>
#include <rclcpp/rclcpp.hpp>
#include <mutex>

class RobotAvailableImpl {
public:
    RobotAvailableImpl(const rclcpp::Node::SharedPtr& node)
        : node_(node), robot1_status_received_(false), robot2_status_received_(false)
    {
        robot1_sub_ = node_->create_subscription<std_msgs::msg::String>(
            "/fred/status", rclcpp::QoS(10).reliable(),
            [this](const std_msgs::msg::String::SharedPtr msg) {
                std::lock_guard<std::mutex> lock(mutex_);
                robot1_status_ = msg->data;
                robot1_status_received_ = true;
            });

        robot2_sub_ = node_->create_subscription<std_msgs::msg::String>(
            "/george/status", rclcpp::QoS(10).reliable(),
            [this](const std_msgs::msg::String::SharedPtr msg) {
                std::lock_guard<std::mutex> lock(mutex_);
                robot2_status_ = msg->data;
                robot2_status_received_ = true;
            });
    }

    bool all_status_received() {
        std::lock_guard<std::mutex> lock(mutex_);
        return robot1_status_received_ && robot2_status_received_;
    }

    bool is_robot_waiting(const std::string& robot) {
        std::lock_guard<std::mutex> lock(mutex_);
        RCLCPP_INFO(node_->get_logger(), "[%s] Current status: fred=%s, george=%s", 
                    robot.c_str(), robot1_status_.c_str(), robot2_status_.c_str());
        if (robot == "fred") return robot1_status_ == "waiting";
        if (robot == "george") return robot2_status_ == "waiting";
        return false;
    }

    bool both_waiting() {
        std::lock_guard<std::mutex> lock(mutex_);
        return robot1_status_ == "waiting" && robot2_status_ == "waiting";
    }

private:
    rclcpp::Node::SharedPtr node_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr robot1_sub_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr robot2_sub_;
    std::string robot1_status_;
    std::string robot2_status_;
    bool robot1_status_received_;
    bool robot2_status_received_;
    std::mutex mutex_;
};

static std::shared_ptr<RobotAvailableImpl> impl_;

RobotAvailable::RobotAvailable(const std::string& name, const BT::NodeConfiguration& config, const rclcpp::Node::SharedPtr& node)
    : BT::CoroActionNode(name, config), node_(node)
{
    if (!impl_) {
        impl_ = std::make_shared<RobotAvailableImpl>(node_);
    }
}

BT::PortsList RobotAvailable::providedPorts()
{
    return { BT::InputPort<std::string>("namespace") };
}

BT::NodeStatus RobotAvailable::tick()
{
    std::string ns;
    if (!getInput("namespace", ns))
    {
        RCLCPP_ERROR(node_->get_logger(), "RobotAvailable: missing 'namespace' input.");
        return BT::NodeStatus::FAILURE;
    }

    // Wait until we have received at least one status message from both robots
    while (!impl_->all_status_received())
    {
        setStatusRunningAndYield();
    }

    if (impl_->both_waiting() && ns == "fred") {
        RCLCPP_INFO(node_->get_logger(), "[%s] Both robots waiting, prioritizing fred", ns.c_str());
        return BT::NodeStatus::SUCCESS;
    }

    if (impl_->both_waiting() && ns == "george") {
        RCLCPP_INFO(node_->get_logger(), "[%s] Both robots waiting, prioritizing fred", ns.c_str());
        return BT::NodeStatus::FAILURE;
    }

    if (impl_->is_robot_waiting(ns)) {
        RCLCPP_INFO(node_->get_logger(), "[%s] Robot available", ns.c_str());
        return BT::NodeStatus::SUCCESS;
    }

    RCLCPP_INFO(node_->get_logger(), "[%s] Robot already delivering", ns.c_str());
    return BT::NodeStatus::FAILURE;
}

std::shared_ptr<RobotAvailableImpl> RobotAvailable::impl_ = nullptr;