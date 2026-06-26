from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(
            package='web_interface',
            executable='web_interface',
            name='web_interface',
            output='screen'
        ),
        Node(
            package='web_interface',
            executable='test_subscriber.py',
            name='test_subscriber',
            output='screen'
        )
    ])
#%%
