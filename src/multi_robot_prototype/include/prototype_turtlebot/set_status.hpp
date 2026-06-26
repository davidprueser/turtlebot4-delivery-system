#include <behaviortree_cpp/action_node.h>
#include <std_msgs/msg/string.hpp>
#include <rclcpp/rclcpp.hpp>

class SetStatus : public BT::SyncActionNode
{
public:
    SetStatus(const std::string& name, const BT::NodeConfiguration& config,
              const rclcpp::Node::SharedPtr& node)
        : BT::SyncActionNode(name, config), node_(node)
    {
    }

    static BT::PortsList providedPorts();
    BT::NodeStatus tick() override;

private:
    rclcpp::Node::SharedPtr node_;
};