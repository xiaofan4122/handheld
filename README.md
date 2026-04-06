# LiDAR_Inertial_Visual_Handhold

### 📰 News

## 1. Introduction
This repository provides the **Models files** (with suffix “\*.stp, “\*.SLDPRT and \*.SLDASM”) for **our handheld devices**, which can be opened and edited with [*Solidworks*](https://www.solidworks.com). The synchronization of the Mid-360 and camera is done using the PTP protocol, which is a network protocol that doesn't require an external trigger. The Orin is set as the master, and both the MID-360 and the camera will use the master timestamp.

<div align="center">
<img src="./Images/handhold1.png"  width="30.0%" />
</div>

## 2. Relevant guidance video

## 3. Guide to Installation

### 3.1 Root Directory

### 3.2 Assembly instruction
The assembly instructions are demonstrated in the GIFs below. Each module is clearly labeled corresponding to the name of its file in the Models folder. 

<p align="center">
  <img src="./Images/1.gif" alt="1" width="70%">
</p>

### 3.3 Electronic connection
The electronic connection of the overall system is shown in the figure below.

<p align="center">
  <img src="./Images/Connection.png" alt="1" width="60%">
</p>

The **Battery (12V)** serves as the main power source of the system. Its output is first connected to the **Power Distribution Board (PDB)**, which distributes power to the **Livox Mid-360**, the **Camera**, and the **Orin Nano**. In addition, the **PDB** also supplies power to the **DC-DC converter**. The **Converter** steps the voltage down to 5V and provides the required power supply for the **UGREEN 5-Port Gigabit Switch**.

For data communication, the **Mid-360** and the **Camera** are connected to the **Switch** through data cables. The **Switch** functions as a communication hub, collecting data from the sensors and forwarding it to the **Orin**. In this architecture, the **Orin** acts as the central computing platform, receiving LiDAR data from the **Mid-360** and image data from the **Camera** for further processing, such as perception and sensor fusion.

For timestamp synchronization, the system adopts the Precision Time Protocol (PTP) over Ethernet. In this configuration, the **Orin Nano** serves as the PTP master clock, while the **Livox Mid-360** and the **Camera** function as slave devices. Once the system is started, the **Orin** continuously transmits PTP synchronization messages over the Ethernet network, and the switch forwards these messages to the connected sensors. The **Mid-360** supports IEEE 1588v2.0 and can automatically synchronize its internal clock to the master clock after joining the network. The **Camera** can likewise synchronize its timestamp register through IEEE 1588 once the corresponding PTP function is enabled. Further details can be found in the technical manuals of the [Livox MID-360](https://www.livoxtech.com/cn/mid-360) and [MV-CS050-10GC](https://www.hikrobotics.com/cn/machinevision/productdetail/?id=7484).

## 4. How to run the driver

### 4.1 Prerequisites
Download and install [Hikvision MVS-SDK](https://www.hikrobotics.com/en/machinevision/service/download/?module=0&fileType=2&title=Machine%20Vision%20Industrial%20Camera%20SDK%20V4.7.0%20Runtime%20Package%EF%BC%88Linux%EF%BC%89) and [Livox-SDK2](https://github.com/Livox-SDK/Livox-SDK2). 

### 4.2 Execution Steps
1. Launch the MVS camera driver with trigger mode:
```bash
rosrun hik_camera_ros_driver hik_camera_node _image_topic:=/camera/image _exposure_topic:=/camera/exposure_time _gain_topic:=/camera/gain _device_timestamp_topic:=/camera/device_timestamp
```
For more details, see [Hik Camera Ros Driver](https://github.com/xiaofan4122/hik_camera_ros_driver) 

2. Start the Livox LiDAR driver:
```bash
roslaunch livox_ros_driver2 msg_MID360.launch
```

3. Record sensor data:
```bash
rosbag record -O ${bag_name} /livox/imu /livox/lidar
rosbag record -O ${bag_name} /camera/image/compressed /camera/exposure_time /camera/gain
```

4. Image Visualization
```bash 
rosrun image_view image_view image:=/camera/image
```

## 5. Materials (only for reference)
| Item  | Picture  | Link  |
| :------------: | :------------: | :------------: |
| Livox MID-360 | <img src="./Images/MID-360.png" width=20%  /> | [Livox MID-360](https://www.livoxtech.com/cn/mid-360) |
| Camera Len | <img src="./Images/len.png" width=20%  /> | [MV-CS050-10GC](https://www.hikrobotics.com/cn/machinevision/productdetail/?id=7484) |
| Orin Nano | <img src="./Images/orin.png" width=20%  /> | [NVIDIA Jetson Orin Nano Super Developer Kit](https://www.nvidia.com/de-de/autonomous-machines/embedded-systems/jetson-orin/nano-super-developer-kit/ ) |
| Battery | <img src="./Images/battery.png" width=30%  /> | [12V 5100mAh](https://item.jd.com/product/R_NVtsHw5OEOQOIz0uktYQ.html) |
| UGREEN 5-Port Switch | <img src="./Images/switch.png" width=30%  /> | [UGREEN 5‑Port Gigabit Switch](https://www.lulian.cn/product/1450.html) |
| Power Distribution Board | <img src="./Images/PDB.png" width=30%  /> | [PDB01 Power Distribution Board, Version 1.3](https://holybro.com/products/power-distribution-board-pdb) |
| DC-DC Converter (5V) | <img src="./Images/converter.png" width=30%  /> | [DC to DC Converter, 5V Output](https://www.wiredwatts.com/5vstepdown) |

## 6. License

