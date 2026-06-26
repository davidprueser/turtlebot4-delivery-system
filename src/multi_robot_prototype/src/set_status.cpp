#include "prototype_turtlebot/set_status.hpp"
#include <rclcpp/rclcpp.hpp>
#include <unordered_map>


BT::PortsList SetStatus::providedPorts()
{
    return {
        BT::InputPort<std::string>("namespace", "default", "Robot namespace"),
        BT::InputPort<std::string>("status", "Status to set (waiting, delivering, etc.)")
    };
}


BT::NodeStatus SetStatus::tick()
{
    std::string ns;
    if (!getInput("namespace", ns))
    {
        RCLCPP_ERROR(node_->get_logger(), "SetStatus: missing 'namespace' input.");
        return BT::NodeStatus::FAILURE;
    }

    std::string status;
    if (!getInput("status", status))
    {
        RCLCPP_ERROR(node_->get_logger(), "SetStatus: missing 'status' input.");
        return BT::NodeStatus::FAILURE;
    }

    // Use a static map to keep publishers alive for each namespace, with transient_local QoS
    static std::unordered_map<std::string, rclcpp::Publisher<std_msgs::msg::String>::SharedPtr> pubs;
    if (pubs.find(ns) == pubs.end())
    {
        rclcpp::QoS qos(rclcpp::KeepLast(1));
        qos.transient_local();
        pubs[ns] = node_->create_publisher<std_msgs::msg::String>(
            "/" + ns + "/status", qos);
    }
    auto pub = pubs[ns];

    std_msgs::msg::String msg;
    msg.data = status;
    pub->publish(msg);

    RCLCPP_INFO(node_->get_logger(), "[%s] Status published: %s", ns.c_str(), status.c_str());
    return BT::NodeStatus::SUCCESS;
}