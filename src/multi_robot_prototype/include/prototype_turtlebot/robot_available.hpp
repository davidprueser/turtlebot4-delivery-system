#include <behaviortree_cpp/action_node.h>
#include <std_msgs/msg/string.hpp>
#include <rclcpp/rclcpp.hpp>

class RobotAvailable : public BT::CoroActionNode
{
public:
    RobotAvailable(const std::string& name, const BT::NodeConfiguration& config,
                   const rclcpp::Node::SharedPtr& node);
    static BT::PortsList providedPorts();
    BT::NodeStatus tick() override;

private:
    rclcpp::Node::SharedPtr node_;
    static std::shared_ptr<class RobotAvailableImpl> impl_;
};
