#include "prototype_turtlebot/task_manager.hpp"
#include "prototype_turtlebot/msg/task.hpp"
#include "prototype_turtlebot/msg/task_completion.hpp"
#include <behaviortree_cpp/bt_factory.h>
#include <rclcpp/rclcpp.hpp>
#include <queue>
#include <mutex>
#include <optional>

using namespace std::chrono_literals;

TaskManager::TaskManager(const std::string& name, 
                        const BT::NodeConfiguration& config,
                        rclcpp::Node::SharedPtr node)
    : BT::StatefulActionNode(name, config), 
      node_(node),
      current_task_(std::nullopt)
{
    // Initialize subscribers
    sender_sub_ = node_->create_subscription<geometry_msgs::msg::Point>(
        "/sender_location", 10,
        [this](const geometry_msgs::msg::Point::SharedPtr msg) {
            addTask(*msg, 0);
        });

    receiver_sub_ = node_->create_subscription<geometry_msgs::msg::Point>(
        "/receiver_location", 10,
        [this](const geometry_msgs::msg::Point::SharedPtr msg) {
            if(current_task_.has_value()) {
                std::lock_guard<std::mutex> lock(mutex_);
                current_task_->receiver = *msg;
            }
        });

    priority_sub_ = node_->create_subscription<std_msgs::msg::String>(
        "/high_priority", 10,
        [this](const std_msgs::msg::String::SharedPtr msg) {
            promoteTask();
        });

    completion_sub_ = node_->create_subscription<prototype_turtlebot::msg::TaskCompletion>(
        "/task_completion", 10,
        [this](const prototype_turtlebot::msg::TaskCompletion::SharedPtr msg) {
            handleCompletion(*msg);
        });

    // Initialize publishers
    task_pub_ = node_->create_publisher<prototype_turtlebot::msg::Task>(
        "/current_task", 10);

    // Initialize robot status
    robots_ = {
        {"robot1", {true, 100}},
        {"robot2", {true, 100}}
    };

    // Status update timer
    status_timer_ = node_->create_wall_timer(
        1s, [this]() { updateRobotStatus(); });
}

BT::PortsList TaskManager::providedPorts()
{
    return {
        BT::OutputPort<std::string>("robot_id"),
        BT::OutputPort<geometry_msgs::msg::Point>("sender"),
        BT::OutputPort<geometry_msgs::msg::Point>("receiver"),
        BT::OutputPort<std::string>("task_id")
    };
}

BT::NodeStatus TaskManager::onStart()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!high_priority_queue_.empty() || !normal_priority_queue_.empty()) {
        return BT::NodeStatus::RUNNING;
    }
    return BT::NodeStatus::FAILURE;
}

BT::NodeStatus TaskManager::onRunning()
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check if current task is complete
    if (current_task_ && !current_robot_.empty()) {
        return BT::NodeStatus::RUNNING;
    }

    // Assign new task if available
    if (!high_priority_queue_.empty() || !normal_priority_queue_.empty()) {
        if (assignTaskToRobot()) {
            return BT::NodeStatus::SUCCESS;
        }
    }

    return BT::NodeStatus::RUNNING;
}

void TaskManager::onHalted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    current_task_ = std::nullopt;
    current_robot_ = "";
}

void TaskManager::addTask(const geometry_msgs::msg::Point& sender, int8_t priority)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    prototype_turtlebot::msg::Task new_task;
    new_task.task_id = "task_" + std::to_string(task_counter_++);
    new_task.sender = sender;
    new_task.priority = priority;  // Already int8_t
    new_task.validated = false;

    if (priority == 1) {  // Compare with integer 1 for high priority
        high_priority_queue_.push(new_task);
        RCLCPP_INFO(node_->get_logger(), "Added high priority task %s", 
                   new_task.task_id.c_str());
    } else {
        normal_priority_queue_.push(new_task);
        RCLCPP_INFO(node_->get_logger(), "Added normal priority task %s", 
                   new_task.task_id.c_str());
    }
}

void TaskManager::promoteTask()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!normal_priority_queue_.empty()) {
        auto task = normal_priority_queue_.front();
        normal_priority_queue_.pop();
        task.priority = 1;
        high_priority_queue_.push(task);
        RCLCPP_INFO(node_->get_logger(), "Promoted task %s to high priority", 
                   task.task_id.c_str());
    }
}

bool TaskManager::assignTaskToRobot()
{
    // Get next task (prioritize high priority queue)
    prototype_turtlebot::msg::Task task;
    if (!high_priority_queue_.empty()) {
        task = high_priority_queue_.front();
        high_priority_queue_.pop();
    } else if (!normal_priority_queue_.empty()) {
        task = normal_priority_queue_.front();
        normal_priority_queue_.pop();
    } else {
        return false;
    }

    // Find available robot
    for (auto& [robot_id, status] : robots_) {
        if (status.waiting) {
            current_task_ = task;
            current_robot_ = robot_id;
            status.waiting = false;

            // Publish task assignment
            task.robot_id = robot_id;
            task_pub_->publish(task);

            // --- NEW: Publish sender and receiver to robot-specific topics ---
            // Create publishers for this robot if not already created
            static std::map<std::string, rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr> sender_pubs;
            static std::map<std::string, rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr> receiver_pubs;

            if (sender_pubs.find(robot_id) == sender_pubs.end()) {
                sender_pubs[robot_id] = node_->create_publisher<geometry_msgs::msg::Point>(
                    "/" + robot_id + "/sender_location", 10);
            }
            if (receiver_pubs.find(robot_id) == receiver_pubs.end()) {
                receiver_pubs[robot_id] = node_->create_publisher<geometry_msgs::msg::Point>(
                    "/" + robot_id + "/receiver_location", 10);
            }

            sender_pubs[robot_id]->publish(task.sender);
            receiver_pubs[robot_id]->publish(task.receiver);

            // Set behavior tree outputs
            setOutput("robot_id", robot_id);
            setOutput("sender", task.sender);
            setOutput("task_id", task.task_id);

            RCLCPP_INFO(node_->get_logger(), 
                       "Assigned task %s to %s", 
                       task.task_id.c_str(), 
                       robot_id.c_str());
            return true;
        }
    }

    return false;
}

void TaskManager::handleCompletion(const prototype_turtlebot::msg::TaskCompletion& msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_task_ && current_task_->task_id == msg.task_id) {
        robots_[current_robot_].available = true;
        RCLCPP_INFO(node_->get_logger(), 
                   "Task %s completed by %s", 
                   msg.task_id.c_str(), 
                   current_robot_.c_str());
        current_task_ = std::nullopt;
        current_robot_ = "";
    }
}

void TaskManager::updateRobotStatus()
{
    std::lock_guard<std::mutex> lock(mutex_);
    // Here you would update robot battery levels and availability
    // based on actual robot status messages
}
