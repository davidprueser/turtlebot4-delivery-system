import os
from glob import glob
from setuptools import setup

package_name = 'web_interface'

setup(
    name=package_name,
    version='0.0.0',
    packages=[package_name],
    data_files=[
        ('share/ament_index/resource_index/packages',
         ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        # Install launch files
        (os.path.join('share', package_name, 'launch'),
         glob('launch/*.launch.py')),
        # Install web templates and static files directly under share/web_interface/
        (os.path.join('share', package_name, 'static'),
         glob('web_interface/static/**/*.*', recursive=True)),
        (os.path.join('share', package_name, 'templates'),
         glob('web_interface/templates/**/*.*', recursive=True)),
    ],
    install_requires=['setuptools', 'flask', 'flask_socketio', 'simple-websocket'],
    zip_safe=False,  # Important for ROS 2 packages
    maintainer='meike',
    maintainer_email='wienholt@uni-bremen.de',
    description='Web interface for turtlebot delivery system',
    license='Apache License 2.0',
    entry_points={
        'console_scripts': [
            'web_interface = web_interface.web_node:main',
            'test_subscriber = web_interface.test_subscriber:main',
        ],
    },

)
