<h1 align="center">Handheld</h1>

<p align="center">
  <strong>激光雷达、IMU 与相机硬件同步采集</strong><br>
  <a href="./README.md">English</a> · <a href="#建图演示">演示</a> · <a href="#机械装配">装配</a> · <a href="#供电与接线">接线</a> · <a href="#ros-1">ROS 1</a> · <a href="#引用">引用</a>
</p>

<p align="center">
  <img src="./Images/handheld.jpg" alt="手持设备的操作侧与采集侧，标有屏幕、电池、相机、雷达和 Orin" width="100%">
</p>

**Jetson Orin Nano** 记录点云、IMU 数据和图像。**STM32 电源与授时板**向 Livox MID-360 发送 PPS 和 GPRMC，并以 **10 Hz** 触发海康相机。

## 建图演示

<p align="center">
  <img src="./Images/mapping.webp" alt="实时点云建图、运动轨迹与同步相机画面" width="100%">
</p>

## 机械装配

先将支架固定在安装面板上，再安装雷达、相机、Orin 和显示屏。

<p align="center">
  <a href="./Images/assembly.png"><img src="./Images/assembly.gif" alt="支架、传感器、屏幕、安装面板、手柄和底盒的三维装配动画" width="82%"></a>
</p>

## 供电与接线

**接线前断开电池。** 将 Orin、雷达和相机接入同一台千兆交换机。确认各路电压和极性无误后再接电池。

<p align="center">
  <a href="./Images/wiring.png"><img src="./Images/wiring.gif" alt="接线顺序。蓝色为网线，橙色为电源，绿色为授时和触发信号" width="100%"></a>
</p>

<details>
<summary>电源极性与传感器接口</summary>

正对设备端接口，按定位槽确认方向。绿色高亮显示雷达授时和相机触发针脚。

<p align="center">
  <a href="./Images/m12.png"><img src="./Images/m12.png" alt="MID-360 的 M12 接口，1、9 脚接 12–24 V 直流正极，2、3 脚接地，8 脚接 PPS，10 脚接 GPRMC" width="440"></a>
  <a href="./Images/p7.png"><img src="./Images/p7.png" alt="海康 P7 接口，2 脚接 Line0+，5 脚接 Line0−" width="440"></a>
</p>

- **电源** · XT60 和 XT30 均为 1 脚负、2 脚正。交换机电源口 1 脚接 5 V，2 脚接地。
- **雷达** · 板端 PPS / RMC 从下往上依次为 PPS、GPRMC 和信号地。
- **相机** · CAM TRIG 下针接 Line0+，上针接 Line0−。**Line0− 不可并接电源地。**

</details>

## ROS 1

[livox_ros_driver2](./Drivers/ros1/livox-a41.patch) 只接收 GPS 授时模式下的点云和 IMU 数据。[hik_camera_ros_driver](./Drivers/ros1/hik-a41.patch) 结合相机帧开始事件和雷达 IMU 时间戳，估算图像触发时刻。

<details>
<summary>1 · 编译驱动</summary>

在 Ubuntu 20.04 和 ROS Noetic 环境中安装 [Livox-SDK2](https://github.com/Livox-SDK/Livox-SDK2#2-installation) 和 [海康 MVS](https://www.hikrobotics.com/en/machinevision/service/download/) 开发包。Orin 选用 ARM64。

在仓库根目录运行以下命令，创建 catkin 工作空间并编译两个驱动。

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
<summary>2 · 设置 MID-360 的 IP 地址</summary>

编辑 [MID360_config.json](https://github.com/xiaofan4122/handheld/blob/aaa2c8f69971f648d750893a4d3aa771160b86b0/livox_ros_driver2/config/MID360_config.json#L13-L28)，只修改下面五个 IP 字段，保留其余字段。

**主机** · 将 `MID360.host_net_info` 下的四个 IP 都设为 Orin 的有线网卡地址。

```json
{
  "cmd_data_ip":   "192.168.137.50",
  "push_msg_ip":   "192.168.137.50",
  "point_data_ip": "192.168.137.50",
  "imu_data_ip":   "192.168.137.50"
}
```

**雷达** · 将 `lidar_configs[0].ip` 设为 MID-360 的地址。

```json
{ "ip": "192.168.137.150" }
```

</details>

<details>
<summary>3 · 配置相机、启动与录包</summary>

在 MVS 中将相机设为同网段的独立地址，如 `192.168.137.122`。开启触发，选择 **FrameBurstStart** 和 **Line0 上升沿**，每次触发采集一帧。关闭 PTP 和内部限帧，将 **UserSet2** 设为开机预设，退出 MVS。

在工作空间根目录打开三个终端，各执行一次 `source devel/setup.bash`，再分别运行以下命令。

```bash
roscore

roslaunch livox_ros_driver2 msg_MID360.launch

rosrun hik_camera_ros_driver hik_camera_node _user_set:=2 \
  _image_topic:=/camera/image _device_timestamp_topic:=/camera/device_timestamp \
  _trigger_timestamp_topic:=/camera/trigger_timestamp
```

在另一个已加载工作空间的终端录包，按 **Ctrl+C** 结束并保存。

```bash
rosbag record /livox/lidar /livox/imu /camera/image/compressed \
  /camera/device_timestamp /camera/trigger_timestamp /camera/recovered_stamp
```

STM32 复位后，重启驱动并录制新包。

</details>

## 引用

如果您在研究中使用了本手持设备，请引用我们的论文 [Elevator-LIO](https://arxiv.org/abs/2605.24495)。

```bibtex
@article{zhang2026elevatorlio,
  title={Elevator-LIO: Robust LiDAR-Inertial Odometry for Multi-Floor Navigation under Elevator-Induced Non-Inertial Motion},
  author={Zhang, Yifan and Huang, Yudong and Zhang, Yuchong and Li, Changze and Liu, Haoran and Yang, Ming and Qin, Tong},
  journal={arXiv preprint arXiv:2605.24495},
  year={2026}
}
```
