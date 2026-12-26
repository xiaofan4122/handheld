<h1 align="center">Handheld</h1>

<p align="center">
  <strong>Synchronized LiDAR, IMU and camera capture</strong><br>
  <a href="./README.zh-CN.md">简体中文</a> · <a href="#mapping-demo">Demo</a> · <a href="#assembly">Assembly</a> · <a href="#wiring">Wiring</a> · <a href="#ros-1">ROS 1</a> · <a href="#citation">Citation</a>
</p>

<p align="center">
  <img src="./Images/handheld.jpg" alt="Both sides of the handheld unit with the display, battery, camera, LiDAR and Orin labeled" width="100%">
</p>

A **Jetson Orin Nano** records point clouds, IMU data and images. The **STM32 power and timing board** sends PPS and GPRMC to the Livox MID-360 and triggers the Hikrobot camera at **10 Hz**.

## Mapping demo

<p align="center">
  <img src="./Images/mapping.webp" alt="Live point cloud mapping with the trajectory and synchronized camera view" width="100%">
</p>

## Assembly

Secure the bracket to the mounting plate, then install the LiDAR, camera, Orin and display.

<p align="center">
  <a href="./Images/assembly.png"><img src="./Images/assembly.gif" alt="Exploded view of the bracket, sensors, display, mounting plate, handles and enclosure" width="82%"></a>
</p>

## Wiring

**Disconnect the battery before wiring.** Connect the Orin, LiDAR and camera to the same gigabit switch. Verify the voltage and polarity of each output before reconnecting the battery.

<p align="center">
  <a href="./Images/wiring.png"><img src="./Images/wiring.gif" alt="Wiring sequence with Ethernet in blue, power in orange and timing signals in green" width="100%"></a>
</p>

<details>
<summary>Power polarity and sensor connectors</summary>

Face the connector on each device and align the keyway with the drawing. Green highlights the LiDAR timing and camera trigger pins.

<p align="center">
  <a href="./Images/m12.png"><img src="./Images/m12.png" alt="MID-360 M12 connector with 12–24 V DC input on pins 1 and 9, ground on pins 2 and 3, PPS on pin 8 and GPRMC on pin 10" width="440"></a>
  <a href="./Images/p7.png"><img src="./Images/p7.png" alt="Hikrobot P7 connector with Line0+ on pin 2 and Line0− on pin 5" width="440"></a>
</p>

- **Power** · XT60 and XT30 use pin 1 for negative and pin 2 for positive. The switch header supplies 5 V on pin 1 and ground on pin 2.
- **LiDAR** · From bottom to top, the PPS / RMC header carries PPS, GPRMC and signal ground.
- **Camera** · Connect the lower CAM TRIG pin to Line0+ and the upper pin to Line0−. **Keep Line0− separate from power ground.**

</details>

## ROS 1

[livox_ros_driver2](./Drivers/ros1/livox-a41.patch) accepts point clouds and IMU data only in GPS timing mode. [hik_camera_ros_driver](./Drivers/ros1/hik-a41.patch) uses camera frame start events and LiDAR IMU timestamps to estimate each image’s trigger time.

<details>
<summary>1 · Build the drivers</summary>

On Ubuntu 20.04 with ROS Noetic, install [Livox-SDK2](https://github.com/Livox-SDK/Livox-SDK2#2-installation) and the [Hikrobot MVS](https://www.hikrobotics.com/en/machinevision/service/download/) development kit. Choose ARM64 for the Orin.

Run these commands from the repository root to create a catkin workspace and build both drivers.

```bash
source /opt/ros/noetic/setup.bash
sudo apt install git build-essential cmake libapr1-dev libx11-dev ros-noetic-pcl-ros \
  ros-noetic-image-transport ros-noetic-compressed-image-transport

bash Drivers/ros1/prepare.sh ~/handheld_ros &&
  cd ~/handheld_ros &&
  catkin_make -j2 -DROS_EDITION=ROS1 -DCMAKE_BUILD_TYPE=Release
```

</details>

<details>
<summary>2 · Set the MID-360 network addresses</summary>

In [MID360_config.json](https://github.com/xiaofan4122/handheld/blob/aaa2c8f69971f648d750893a4d3aa771160b86b0/livox_ros_driver2/config/MID360_config.json#L13-L28), edit only the five IP fields shown below. Keep all other fields unchanged.

**Host** · Set all four IP fields in `MID360.host_net_info` to the Orin’s wired network address.

```json
{
  "cmd_data_ip":   "192.168.137.50",
  "push_msg_ip":   "192.168.137.50",
  "point_data_ip": "192.168.137.50",
  "imu_data_ip":   "192.168.137.50"
}
```

**LiDAR** · Set `lidar_configs[0].ip` to the MID-360 address.

```json
{ "ip": "192.168.137.150" }
```

</details>

<details>
<summary>3 · Configure the camera, launch and record</summary>

In MVS, assign the camera a unique address on the same subnet, e.g. `192.168.137.122`. Enable **FrameBurstStart** with one frame per **Line0 rising edge**. Disable PTP and the internal frame rate limit. Save **UserSet2** as the startup preset and close MVS.

Open three terminals at the workspace root. Run `source devel/setup.bash` in each, then run one command per terminal.

```bash
roscore

roslaunch livox_ros_driver2 msg_MID360.launch

rosrun hik_camera_ros_driver hik_camera_node _user_set:=2 \
  _image_topic:=/camera/image _device_timestamp_topic:=/camera/device_timestamp \
  _trigger_timestamp_topic:=/camera/trigger_timestamp
```

In a fourth terminal, source the workspace and start recording. Press **Ctrl+C** to stop and save the bag.

```bash
rosbag record /livox/lidar /livox/imu /camera/image/compressed \
  /camera/device_timestamp /camera/trigger_timestamp /camera/recovered_stamp
```

After an STM32 reset, restart the drivers and record a new bag.

</details>

## Citation

If you use this handheld device in your research, please cite our paper [Elevator-LIO](https://arxiv.org/abs/2605.24495).

```bibtex
@article{zhang2026elevatorlio,
  title={Elevator-LIO: Robust LiDAR-Inertial Odometry for Multi-Floor Navigation under Elevator-Induced Non-Inertial Motion},
  author={Zhang, Yifan and Huang, Yudong and Zhang, Yuchong and Li, Changze and Liu, Haoran and Yang, Ming and Qin, Tong},
  journal={arXiv preprint arXiv:2605.24495},
  year={2026}
}
```
