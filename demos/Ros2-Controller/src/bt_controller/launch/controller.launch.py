#!/usr/bin/env python3

import launch
import os
from ament_index_python.packages import get_package_share_directory
from launch_ros.actions import Node

def generate_launch_description():

    config = os.path.join(
        get_package_share_directory('behavior_tree_controller'),
        'config',
        'bt_executor.yaml'
    )

    bt_executor = Node(
        package="behavior_tree_controller",
        executable="bt_executor",
        output="screen",
        parameters = [config]
    )
    

    return launch.LaunchDescription([bt_executor])
