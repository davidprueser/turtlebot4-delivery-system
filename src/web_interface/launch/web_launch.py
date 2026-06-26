from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='prototype_turtlebot',
            executable='web_node.py',
            output='screen',
        )
    ])
