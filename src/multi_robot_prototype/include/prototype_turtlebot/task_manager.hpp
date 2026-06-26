#include "prototype_turtlebot/msg/task.hpp"
#include "prototype_turtlebot/msg/task_completion.hpp"
#include <behaviortree_cpp/bt_factory.h>
#include <rclcpp/rclcpp.hpp>
#include <queue>
#include <mutex>
#include <optional>

using namespace BT;

struct RobotStatus {
    bool available;
    float battery;
};

class TaskManager : public BT::StatefulActionNode {
public:
    TaskManager(const std::string& name,
               const BT::NodeConfiguration& config,
               rclcpp::Node::SharedPtr node);

    static BT::PortsList providedPorts();

    BT::NodeStatus onStart() override;
    BT::NodeStatus onRunning() override;
    void onHalted() override;

private:
    void addTask(const geometry_msgs::msg::Point& sender, int8_t priority);
    void promoteTask();
    bool assignTaskToRobot();
    void handleCompletion(const prototype_turtlebot::msg::TaskCompletion& msg);
    void updateRobotStatus();

    rclcpp::Node::SharedPtr node_;
    std::mutex mutex_;

    std::queue<prototype_turtlebot::msg::Task> normal_priority_queue_;
    std::queue<prototype_turtlebot::msg::Task> high_priority_queue_;
    std::optional<prototype_turtlebot::msg::Task> current_task_;
    std::string current_robot_;
    std::map<std::string, RobotStatus> robots_;

    rclcpp::Subscription<geometry_msgs::msg::Point>::SharedPtr sender_sub_;
    rclcpp::Subscription<geometry_msgs::msg::Point>::SharedPtr receiver_sub_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr priority_sub_;
    rclcpp::Subscription<prototype_turtlebot::msg::TaskCompletion>::SharedPtr completion_sub_;
    rclcpp::Publisher<prototype_turtlebot::msg::Task>::SharedPtr task_pub_;
    rclcpp::TimerBase::SharedPtr status_timer_;

    size_t task_counter_ = 0;
};