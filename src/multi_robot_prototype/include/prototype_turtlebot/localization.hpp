//
// Created by dprueser on 9/9/25.
//

#ifndef SECORO_WS_LOCALIZATION_HPP
#define SECORO_WS_LOCALIZATION_HPP

#include <behaviortree_cpp/action_node.h>
#include <std_msgs/msg/string.hpp>
#include <rclcpp/rclcpp.hpp>

class Localize : public BT::SyncActionNode
{
public:
    Localize(const std::string& name, const BT::NodeConfiguration& config,
              const rclcpp::Node::SharedPtr& node)
        : BT::SyncActionNode(name, config), node_(node) {}

    static BT::PortsList providedPorts();
    BT::NodeStatus tick() override;

private:
    rclcpp::Node::SharedPtr node_;
};

#endif //SECORO_WS_LOCALIZATION_HPP
