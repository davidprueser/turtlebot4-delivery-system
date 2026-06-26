#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_ros2/bt_action_node.hpp>
#include "ament_index_cpp/get_package_share_directory.hpp"
#include <rclcpp/rclcpp.hpp>
#include <fstream>
#include "prototype_turtlebot/dock_action.hpp"
#include "prototype_turtlebot/check_condition.hpp"
#include "prototype_turtlebot/undock_action.hpp"
#include "prototype_turtlebot/dock_status.hpp"
#include "prototype_turtlebot/navigate_to.hpp"
#include "prototype_turtlebot/has_request.hpp"
#include "prototype_turtlebot/has_receiver_location.hpp"
#include "prototype_turtlebot/delivery_validated.hpp"
#include "prototype_turtlebot/set_status.hpp"
#include "prototype_turtlebot/robot_available.hpp"
#include "prototype_turtlebot/notification.hpp"
#include "prototype_turtlebot/localization.hpp"

using namespace BT;

template<typename ActionT>
bool wait_for_action_server(rclcpp::Node::SharedPtr node, const std::string& action_name)
{
  using namespace std::chrono_literals;
  auto client = rclcpp_action::create_client<ActionT>(node, action_name);
  while (!client->wait_for_action_server(1s))
  {
    RCLCPP_WARN(node->get_logger(), "Waiting for action server: %s", action_name.c_str());
    if (!rclcpp::ok()) return false;
  }
  RCLCPP_INFO(node->get_logger(), "Action server available: %s", action_name.c_str());
  return true;
}

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<rclcpp::Node>("multi_robot");

    node->declare_parameter("namespace", "default");
    node->declare_parameter("bt_file", "multi_robot.xml");
    std::string robot_namespace;
    node->get_parameter("namespace", robot_namespace);
    std::string bt_filename;
    node->get_parameter("bt_file", bt_filename);

    auto blackboard = BT::Blackboard::create();
    blackboard->set<std::string>("namespace", robot_namespace);
    if (robot_namespace == "fred") {
        blackboard->set<double>("current_pose_x", 1.7);
        blackboard->set<double>("current_pose_y", -1.43);
        blackboard->set<double>("current_pose_yaw", 0.149);

        blackboard->set<double>("undocked_pose_x", 1.66);
        blackboard->set<double>("undocked_pose_y", -2.1);
        blackboard->set<double>("undocked_pose_yaw", 0.15);
        blackboard->set<double>("undocked_pose_ori_z", 0.702);
        blackboard->set<double>("undocked_pose_ori_w", 0.712);
        } else {
        blackboard->set<double>("current_pose_x", -2.1);
        blackboard->set<double>("current_pose_y", -4.26);
        blackboard->set<double>("current_pose_yaw", 0.004);

        blackboard->set<double>("undocked_pose_x", -2.1);
        blackboard->set<double>("undocked_pose_y", -5.0);
        blackboard->set<double>("undocked_pose_yaw", 0.352);
        blackboard->set<double>("undocked_pose_ori_z", -0.005);
        blackboard->set<double>("undocked_pose_ori_w", 1.0);
    };

    BehaviorTreeFactory factory;

    // RosNodeParams: struct to hold parameters for the action nodes (ref: https://github.com/BehaviorTree/BehaviorTree.ROS2/blob/humble/behaviortree_ros2/include/behaviortree_ros2/ros_node_params.hpp)
    RosNodeParams params;
    params.nh = node;

    factory.registerNodeType<RequestAction>("HasRequest", node);
    factory.registerNodeType<ReceiverAction>("HasReceiverLocation", node);

    RosNodeParams undock_params = params;
    undock_params.default_port_value = "/" + robot_namespace + "/dock";
    factory.registerNodeType<DockAction>("Dock", undock_params);

    RosNodeParams dock_params = params;
    dock_params.default_port_value   = "/" + robot_namespace + "/undock";
    factory.registerNodeType<UndockAction>("Undock", dock_params);

    factory.registerNodeType<CheckDockStatus>("CheckDockStatus", node);

    //  RosNodeParams condition_params = params;
    //  condition_params.= "/dock_status"; // Example topic name
    factory.registerNodeType<CheckCondition>("CheckCondition", node);


    //  RosNodeParams check_and_navigate_params = params;
    //  check_and_navigate_params.default_port_value = "/navigate_to_pose";
    factory.registerNodeType<NavigateToPoseAction>("NavigateToPose", node);
    factory.registerNodeType<DeliveryValidation>("ValidateDelivery", node);
    factory.registerNodeType<SetStatus>("SetStatus", node);
    factory.registerNodeType<RobotAvailable>("RobotAvailable", node);
    factory.registerNodeType<Notification>("Notify", node);
	factory.registerNodeType<Localize>("Localize", node);
    // ...

    wait_for_action_server<nav2_msgs::action::NavigateToPose>(node, "/" + robot_namespace + "/navigate_to_pose");
    wait_for_action_server<irobot_create_msgs::action::Dock>(node, "/" + robot_namespace + "/dock");
    wait_for_action_server<irobot_create_msgs::action::Undock>(node, "/" + robot_namespace + "/undock");

    // Load the XML file that defines the Behavior Tree structure
    std::string bt_ros2_demo_dir = ament_index_cpp::get_package_share_directory("multi_robot_prototype");
    std::string xml_path = bt_ros2_demo_dir + "/config/" + bt_filename;
    auto tree = factory.createTreeFromFile(xml_path, blackboard);

    rclcpp::Rate loop_rate(10);

    while (rclcpp::ok())
    {
    rclcpp::spin_some(node);
    tree.tickOnce();
    loop_rate.sleep();
    }

    rclcpp::shutdown();
    return 0;
}