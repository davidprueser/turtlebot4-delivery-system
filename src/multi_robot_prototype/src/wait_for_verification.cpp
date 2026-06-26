#include "prototype_turtlebot/wait_for_verification.hpp"

WaitForVerification::WaitForVerification(const std::string& name,
                             const BT::NodeConfig& config,
                             const rclcpp::Node::SharedPtr& node)
    : BT::StatefulActionNode(name, config), node_(node)
{
    // Subscription will be created in onStart()
}

BT::PortsList WaitForVerification::providedPorts()
{
    return {
        InputPort<std::string>("topic", "receiver_validation", "Topic name to listen for verification"),
        InputPort<double>("timeout", 600.0, "Timeout in seconds"),
        OutputPort<bool>("received_value", "The boolean value received from the message"),
        OutputPort<std_msgs::msg::Bool>("message", "The complete message received")
    };
}

BT::NodeStatus WaitForVerification::onStart()
{
    // Get topic name from port
    if (!getInput("topic", topic_name_)) {
        // If not provided, use default
        topic_name_ = "receiver_validation";
    }

    // Create subscription
    sub_ = node_->create_subscription<std_msgs::msg::Bool>(
        topic_name_,
        rclcpp::QoS(10).reliable(),
        std::bind(&WaitForVerification::callback, this, std::placeholders::_1));

    // Get timeout from port (convert to milliseconds)
    double timeout_sec = default_timeout_.count() * 60;
    if (getInput("timeout", timeout_sec)) {
        if (timeout_sec <= 0) {
            RCLCPP_WARN(node_->get_logger(), "Invalid timeout value, using default");
            timeout_sec = default_timeout_.count() * 60;
        }
    }

    std::lock_guard<std::mutex> lock(mutex_);
    message_received_ = false;
    start_time_ = std::chrono::steady_clock::now();
    RCLCPP_INFO(node_->get_logger(), "Waiting for delivery validation on topic '%s' (timeout: %.1f seconds).", 
               topic_name_.c_str(), timeout_sec);
    
    return BT::NodeStatus::RUNNING;
}

BT::NodeStatus WaitForVerification::onRunning()
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time_);

    double timeout_sec = default_timeout_.count() * 60;
    getInput("timeout", timeout_sec); // We don't care if this fails here

    if (message_received_) {
        // Set output ports
        setOutput("received_value", last_message_.data);
        setOutput("message", last_message_);
        
        RCLCPP_INFO(node_->get_logger(), "Delivery validated with value: %s", 
                   last_message_.data ? "true" : "false");
        return BT::NodeStatus::SUCCESS;
    }

    if (elapsed.count() >= timeout_sec) {
        RCLCPP_WARN(node_->get_logger(), "Verification timeout reached (%.1f seconds).", timeout_sec);
        return BT::NodeStatus::FAILURE;
    }

    return BT::NodeStatus::RUNNING;
}

void WaitForVerification::onHalted()
{
    std::lock_guard<std::mutex> lock(mutex_);
    message_received_ = false;
    sub_.reset(); // Clean up subscription
}

void WaitForVerification::callback(const std_msgs::msg::Bool::SharedPtr msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    message_received_ = true;
    last_message_ = *msg;
}
