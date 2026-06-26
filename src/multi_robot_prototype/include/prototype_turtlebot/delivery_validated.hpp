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
//#include <multi_robot_prototype/msg/task.hpp>

using namespace BT;

class DeliveryValidation : public BT::StatefulActionNode
{
public:
    DeliveryValidation(const std::string& name,
                  const BT::NodeConfiguration& config,
                  const rclcpp::Node::SharedPtr& node);

    static BT::PortsList providedPorts();
    //std::optional<std::string> current_task_id_;
    //rclcpp::Publisher<multi_robot_prototype::msg::TaskCompletion>::SharedPtr completion_pub_;
    BT::NodeStatus onStart() override;
    BT::NodeStatus onRunning() override;
    void onHalted() override;

private:
    void callback(const std_msgs::msg::Bool::SharedPtr msg);

    rclcpp::Node::SharedPtr node_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_;

    std::mutex mutex_;
    std_msgs::msg::Bool last_point_;
    bool message_received_;
};