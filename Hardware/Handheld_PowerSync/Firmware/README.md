# A4.1 电源授时板固件

适用 U105 为 STM32F103C8T6、Y101 为 16 MHz 无源晶体的 A4.1 板。系统时钟 72 MHz。

| MCU 引脚 | 板上接口 | 输出 |
|---|---|---|
| PA0 / TIM2_CH1 | J108.1、J111.4 | 1 Hz PPS，高电平 10 ms |
| PA9 / USART1_TX | J108.2 | 9600 8N1，每个 PPS 上升沿后发送对应的 GPRMC |
| PA6 / TIM3_CH1 | J109 经 Q106 驱动光耦 | 10 Hz，相机触发高电平 1 ms |
| PB0 / TIM3_CH3 | D120 | 每次相机触发亮 10 ms |

上电从 2026-04-24 00:00:00 开始生成相对采集时间，跨午夜自动进位。沿用上游示例的位置字段。绝对 UTC 和实际位置需要外部授时源。J111 的 PA2/PA3 留给后续主机协议。

## 构建

使用 GNU Arm Embedded Toolchain、[ST CMSIS Device F1 v4.3.5](https://github.com/STMicroelectronics/cmsis-device-f1/tree/v4.3.5) 和 [Arm CMSIS 5.9.0](https://github.com/ARM-software/CMSIS_5/tree/5.9.0)。

```sh
make CMSIS_DEVICE=/path/to/cmsis-device-f1/Include \
     CMSIS_CORE=/path/to/CMSIS_5/CMSIS/Core/Include
```

ELF 与 HEX 带 Flash 地址，BIN 的起始地址为 0x08000000。使用 DAPLink 或其他 CMSIS-DAP 探头时，由板子自行供电。

[上游同步程序](https://github.com/xuankuzcr/LIV_handhold/tree/4567a0543a2d8e7f098e69b2f3e3d7aa41933c90/stm32_timersync-open) · [Livox PPS 与 GPRMC 时序](https://livox-wiki-en.readthedocs.io/en/latest/tutorials/new_product/common/time_sync.html) · [GPL-3.0 许可证](LICENSE)
