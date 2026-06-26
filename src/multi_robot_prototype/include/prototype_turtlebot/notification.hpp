#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_cpp/condition_node.h>
#include <geometry_msgs/msg/point.hpp>
#include <behaviortree_cpp/action_node.h>
#include <rclcpp/rclcpp.hpp>
#include "std_msgs/msg/string.hpp"
#include "std_msgs/msg/bool.hpp"
#include <rclcpp/qos.hpp>
#include <optional>
#include <mutex>
#include <string>


using namespace BT;

class Notification : public BT::SyncActionNode
{
public:
    Notification(const std::string& name,
                  const BT::NodeConfiguration& config,
                  const rclcpp::Node::SharedPtr& node);

    static BT::PortsList providedPorts();

    BT::NodeStatus tick() override;

private:
    void callback(const std_msgs::msg::Bool::SharedPtr msg);

    rclcpp::Node::SharedPtr node_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr sender_pub_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr receiver_pub_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr ui_pub_;

};