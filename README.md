
# drone_system

https://github.com/user-attachments/assets/a6bc19d1-b0e8-4728-a9fa-03c220478973


This project runs a ROS 2 + Gazebo + PX4 simulation stack. For a fresh Ubuntu machine, the following steps are a practical baseline for getting the stack up and running.

> The commands below assume Ubuntu 22.04/24.04 and ROS 2 Humble. If you use a different ROS 2 distro, adjust the package names accordingly.

## 1. Install base system dependencies

```bash
sudo apt update
sudo apt install -y \
  build-essential cmake pkg-config git curl wget gnupg lsb-release \
  software-properties-common python3-pip python3-venv \
  python3-colcon-common-extensions python3-rosdep gnome-terminal
```

## 2. Install ROS 2

```bash
sudo locale-gen en_US en_US.UTF-8
sudo update-locale LC_ALL=en_US.UTF-8 LANG=en_US.UTF-8

sudo apt install -y software-properties-common
sudo add-apt-repository universe



sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key \
  -o /usr/share/keyrings/ros-archive-keyring.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" \
  | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

sudo apt update
sudo apt install -y ros-humble-desktop

echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc
source ~/.bashrc

sudo apt install -y python3-rosdep
sudo rosdep init
rosdep update
```

## 3. Install Gazebo / ROS-GZ support

```bash
sudo apt install -y ros-humble-ros-gz ros-humble-gazebo-msgs ros-humble-gazebo-ros
```

## 4. Install PX4 dependencies

```bash
mkdir -p ~/drone
cd ~/drone
git clone https://github.com/PX4/PX4-Autopilot.git
cd ~/drone/PX4-Autopilot
bash Tools/setup/ubuntu.sh
```

This gives you the PX4 SITL toolchain needed by the launch file.

## 5. Install Micro XRCE-DDS Agent

The launch file expects the `MicroXRCEAgent` executable to be available on your PATH. Install it from the official project instructions or from your preferred package source and confirm it runs:

```bash
MicroXRCEAgent --help
```

## 6. Prepare the workspace sources

Clone the additional PX4 ROS interface repositories into the workspace source directory before building:

```bash
mkdir ~/drone/simulations/
mkdir ~/drone/simulations/ros2_ws
mkdir ~/drone/simulations/ros2_ws/src
cd ~/drone/simulations/ros2_ws/src
git clone https://github.com/PX4/px4_msgs.git
git clone https://github.com/Auterion/px4-ros2-interface-lib.git px4_ros2_interface_library
```

Then build the workspace from the ROS 2 workspace root:

```bash
cd ~/drone/simulations/ros2_ws
source /opt/ros/humble/setup.bash
rosdep install --from-paths src --ignore-src -r -y
colcon build --symlink-install
source install/setup.bash
```

## 7. Install and run QGroundControl (QGC)

Install and start QGroundControl before launching the ROS 2 simulation stack. If you are using the bundled AppImage from this workspace, run:

```bash
chmod +x ~/drone/gcs/QGroundControl-x86_64.AppImage
~/drone/gcs/QGroundControl-x86_64.AppImage
```

Keep QGroundControl running before you start the simulation so it can connect to the PX4 instance.

## 8. Run the simulation

In a separate terminal, start the ROS 2 stack:

```bash
ros2 launch drone_system full_stack.launch.py
```

After the Gazebo/PX4 stack is up, use QGroundControl to connect to the vehicle, arm the drone, and execute the mission from the mission/flight interface.

## 9. Plot results



## Expected behavior checks

| Failure | Expected response |
|---|---|
| Car position stops arriving for too long | Drone should hover and the node should log a warning/error with a timestamp |
| PX4 fails to arm | Retry a few times and shut down cleanly |
| Position update jumps too far in one step | Reject the update, log a warning, and keep the last valid position |
| Gazebo real-time factor drops too low | Log a warning until the simulation recovers |

> Thresholds live in the package configuration and should be adjusted there rather than hardcoded in the source.


