from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
import os

def generate_launch_description():
    bt_file = LaunchConfiguration('bt_file')
    declare_bt_file = DeclareLaunchArgument(
        'bt_file',
        default_value=os.path.join(
            os.getenv('COLCON_PREFIX_PATH').split(':')[0],
            'share/multi_robot_prototype/config/test_bt_delivery.xml'
        ),
        description='Path to the BehaviorTree XML file for the test'
    )

    return LaunchDescription([
        declare_bt_file,
        Node(
            package='multi_robot_prototype',
            executable='multi_robot',
            name='bt_robot1',
            namespace='robot1',
            parameters=[{'bt_xml_file': bt_file}]
        ),
        Node(
            package='multi_robot_prototype',
            executable='multi_robot',
            name='bt_robot2',
            namespace='robot2',
            parameters=[{'bt_xml_file': bt_file}]
        ),
    ])

