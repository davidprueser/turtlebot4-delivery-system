# TurtleBot4 Multi-Robot Package Delivery System

A ROS2 demo of an autonomous package delivery system driven by two TurtleBot4 robots operating simultaneously in a simulated office environment. Robots navigate to pick-up and drop-off locations using Nav2, coordinated through behavior trees (BehaviorTree.CPP) and a Flask-based web interface.

## Architecture

```
web_interface (Flask + SocketIO)
        │ ROS2 topics (sender_location, receiver_location, delivery_validation)
        ▼
multi_robot_prototype (BehaviorTree.CPP)
        │ nav2_msgs/NavigateToPose, irobot_create_msgs (dock/undock)
        ▼
TurtleBot4 robots (fred & george) via Nav2 + Gazebo Sim
```

**Key components:**
- `src/multi_robot_prototype` — C++ ROS2 package; behavior tree nodes for navigation, docking/undocking, task management, localization, and delivery validation
- `src/web_interface` — Python ROS2 package; Flask + SocketIO web UI to submit delivery requests and confirm pick-up/drop-off with passwords
- `world/` — Gazebo office world and Nav2 occupancy map
- `rviz/` — RViz2 configurations for each robot
- `rosbags/` — Recorded test runs for the individual behavior tree nodes
- `tests/` — Playwright-based web interface test

## Dependencies

- ROS2 Jazzy
- [turtlebot4_simulator](https://github.com/turtlebot/turtlebot4_simulator)
- [turtlebot4_navigation](https://github.com/turtlebot/turtlebot4)
- [BehaviorTree.CPP](https://github.com/BehaviorTree/BehaviorTree.CPP) (`behaviortree_cpp`, `behaviortree_ros2`)
- [BehaviorTree.ROS2](https://github.com/BehaviorTree/BehaviorTree.ROS2)
- `nav2_msgs`, `irobot_create_msgs`, `geometry_msgs`, `std_msgs`
- Python: `flask`, `flask-socketio`, `simple-websocket`
- Testing: `pytest`, `playwright`

## System Setup

**Prerequisites:** [ROS2 Jazzy](https://docs.ros.org/en/jazzy/Installation.html) must be installed and sourced before proceeding.

### 1 — Create a ROS2 workspace

```bash
mkdir -p ~/ros2_ws/src
cd ~/ros2_ws/src
```

### 2 — Clone the required simulation repositories

```bash
git clone https://github.com/secorolab/create3_sim.git
git clone https://github.com/secorolab/turtlebot4.git
git clone https://github.com/secorolab/turtlebot4_simulator.git
git clone https://github.com/BehaviorTree/BehaviorTree.ROS2.git
```

### 3 — Clone this repository

```bash
git clone https://github.com/secorolab/turtlebot4-delivery-system.git
```

### 4 — Install system dependencies

```bash
sudo apt update
sudo apt install -y \
  build-essential \
  ros-jazzy-control-msgs \
  ros-jazzy-irobot-create-nodes \
  ros-jazzy-turtlebot4-desktop \
  ros-jazzy-controller-manager \
  ros-jazzy-gz-ros2-control \
  ros-jazzy-ros-gz-interfaces \
  ros-jazzy-nav2-bringup \
  ros-jazzy-behaviortree-cpp
```

### 5 — Build the workspace

From the workspace root:

```bash
cd ~/ros2_ws
colcon build --allow-overriding $(colcon list --names-only)
source install/setup.bash
```

> **Note:** The `--allow-overriding` flag is required because some packages in this workspace are also present in the ROS2 underlay. Re-run `source install/setup.bash` in every new terminal session.

---

## Build

Place this repository inside a ROS2 workspace (e.g. `~/ros2_ws/src/turtlebot4-delivery-system`), then build:

```bash
cd ~/ros2_ws
colcon build --symlink-install --packages-select multi_robot_prototype web_interface
source install/setup.bash
```

> **Note:** `<WORKSPACE>` in the commands below refers to the absolute path to this repo.

---

## Running the Simulation

### 1 — Spawn the two robots in Gazebo

Spawn **fred**:
```bash
ros2 launch turtlebot4_gz_bringup turtlebot4_gz.launch.py \
  world:=office \
  gz_resource_path:=<WORKSPACE>/world/gazebo/models:<WORKSPACE>/world/gazebo/worlds:<WORKSPACE>/world \
  x:=1.6 y:=-2.12 yaw:=-1.56 \
  namespace:=fred use_sim_time:=true
```

Spawn **george** into the same world:
```bash
ros2 launch turtlebot4_gz_bringup turtlebot4_spawn.launch.py \
  world:=office namespace:=george x:=0.0 y:=1.0 use_sim_time:=true
```

### 2 — Start localization for both robots
```bash
ros2 launch turtlebot4_navigation localization.launch.py \
  map:=<WORKSPACE>/world/maps/office.yaml use_sim_time:=true namespace:=fred
```
```bash
ros2 launch turtlebot4_navigation localization.launch.py \
  map:=<WORKSPACE>/world/maps/office.yaml use_sim_time:=true namespace:=george
```

### 3 — Launch RViz for both robots

```bash
ros2 launch turtlebot4_viz view_model.launch.py namespace:=fred
```
```bash
ros2 launch turtlebot4_viz view_model.launch.py namespace:=george
```

Load the corresponding config from `rviz/` inside each RViz window.

### 4 — Start Nav2 for both robots

```bash
ros2 launch turtlebot4_navigation nav2.launch.py use_sim_time:=true namespace:=fred
```
```bash
ros2 launch turtlebot4_navigation nav2.launch.py use_sim_time:=true namespace:=george
```

### 5 — Start the web interface

```bash
ros2 run web_interface web_interface
```

Open [http://localhost:5000](http://localhost:5000). Select sender and recipient rooms to create a delivery request, then confirm pick-up and drop-off with the room passwords (format: `load<room-without-dot>`, e.g. room 2.51 → `load251`; delivery password: `receive251`).

### 6 — Start the behavior tree for each robot

```bash
ros2 run multi_robot_prototype multi_robot --ros-args -p namespace:=fred -p bt_file:=multi_robot.xml
```
```bash
ros2 run multi_robot_prototype multi_robot --ros-args -p namespace:=george -p bt_file:=multi_robot.xml
```

---

## Real-World Scenario

Identical to the simulation steps above, except:
- Skip the Gazebo launch steps.
- Set `use_sim_time:=false` in all commands.

---

## Running Tests

### Functional / Behavior Tree Tests

Individual behavior tree nodes have dedicated test trees in `src/multi_robot_prototype/config/`. Run a specific test by swapping the `bt_file` parameter:

```bash
ros2 run multi_robot_prototype multi_robot --ros-args -p namespace:=fred -p bt_file:=test_bt_docking.xml
```

Recorded test runs are available in `rosbags/` for offline replay.

### Web Interface Test

Build the package first, then run:

```bash
colcon build --symlink-install --packages-select web_interface --event-handlers console_direct+
source install/setup.bash
pytest tests/web_interface/web_interface_test.py
```

Requires `pytest` and `playwright` installed in the ROS2 Python environment.
