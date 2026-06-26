//
// Created by dprueser on 9/9/25.
//

#include "prototype_turtlebot/localization.hpp"
#include <rclcpp/rclcpp.hpp>
#include <unordered_map>
#include <geometry_msgs/msg/pose_with_covariance_stamped.hpp>

BT::PortsList Localize::providedPorts()
{
    return {
        BT::InputPort<std::string>("namespace", "default", "Robot namespace"),
        BT::InputPort<double>("x", "0.0", "X coordinate of the robot"),
        BT::InputPort<double>("y", "0.0", "Y coordinate of the robot"),
        BT::InputPort<double>("yaw", "0.0", "Yaw angle of the robot"),

        BT::InputPort<double>("orientation_z", "0.0", "Z coordinate of the robot orientation"),
        BT::InputPort<double>("orientation_w", "0.0", "W coordinate of the robot orientation"),
    };
}

BT::NodeStatus Localize::tick()
{
    std::string ns;
    if (!getInput("namespace", ns))
    {
        RCLCPP_ERROR(node_->get_logger(), "Self Localization: missing 'namespace' input.");
        return BT::NodeStatus::FAILURE;
    }

    std::string robot_pose;
    std::string full_topic = "/" + ns + "/initialpose";
    double x, y, yaw, orientation_z, orientation_w;

    if (!getInput("x", x) || !getInput("y", y) || !getInput("yaw", yaw)) {
        throw BT::RuntimeError("Self Localization: missing required inputs [x, y, yaw]");
    }

    geometry_msgs::msg::PoseWithCovarianceStamped init_pose;
    init_pose.header.frame_id = "map";
    init_pose.header.stamp = node_->now();

    init_pose.pose.pose.position.x = x;
    init_pose.pose.pose.position.y = y;
    init_pose.pose.pose.position.z = 0.0;

    double half_yaw = yaw * 0.5;
    init_pose.pose.pose.orientation.z = orientation_z;
    init_pose.pose.pose.orientation.w = orientation_w;

    // covariance values required by AMCL
    init_pose.pose.covariance.fill(0.0);
    init_pose.pose.covariance[0] = 0.25;
    init_pose.pose.covariance[7] = 0.25;
    init_pose.pose.covariance[35] = 0.068;

    // Publisher cache (one per namespace)
    static std::unordered_map<std::string,
        rclcpp::Publisher<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr> pubs;

    if (pubs.find(ns) == pubs.end())
    {
        rclcpp::QoS qos(rclcpp::KeepLast(1));
        qos.transient_local();
        pubs[ns] = node_->create_publisher<geometry_msgs::msg::PoseWithCovarianceStamped>(
            full_topic, qos);
    }

    pubs[ns]->publish(init_pose);

    RCLCPP_INFO(node_->get_logger(),
                "[%s] Initial pose published: (x=%.2f, y=%.2f, yaw=%.2f rad)",
                ns.c_str(), x, y, yaw);
    return BT::NodeStatus::SUCCESS;
}
