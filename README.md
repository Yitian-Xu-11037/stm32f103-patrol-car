# STM32F103 双轮差速巡护小车

两台直流减速电机负责行驶和转向，万向轮提供第三个支点。STM32F103 读取车头超声波回波，通过 Gold-P165 控制两轮。支持手动四方向和自动避障，松开控制触点即停止驱动。

**当前版本 V13** · [源码](motor_v13.c) · [烧录文件](motor_v13.hex) · [版本记录](CHANGELOG.md) · [完整交接与验收表](docs/handoff.md)

> 首次通电先架空驱动轮，J12 至 J16 全部松开。手动行驶不会自动避障。自动模式下若一直按住 J12，回波恢复后小车可能自行起步。

| 底盘、电源和车头探头 | 主控在面包板上的朝向 |
| --- | --- |
| ![组装中的双层底盘](images/chassis.jpg) | ![USB 朝上，排针对齐第 1 行](images/controller.jpg) |

照片记录组装过程，部分线缆尚未连接。接线请按下方 V13 图纸，尤其注意 IN5 已改到 PB6。

## 从这里开始

1. [备料和组装](hardware/BOM.md) · 核对主控型号、供电、电阻与接线。
2. [编译、烧录及验收](docs/handoff.md) · 已有固件可直接校验，二次开发从根目录运行下方命令。
3. [控制与避障流程](docs/operation.md) · 先验证松开停车，再试自动模式。
4. [遇到问题](docs/troubleshooting.md) · 按灯态、电压和轮子反应排查。
5. [下一阶段计划](docs/roadmap.md) · 包含实车复测和直行校准。

## 复现 V13

Windows、Python 3、Keil ARM Compiler 6.7。工具链位置不同请先设置 ARMCLANG_BIN。仿真需要 Unicorn。

```powershell
python build.py
python -m pip install unicorn==2.1.4
python test.py
```

2026-12-19 复核结果：重新生成的 HEX 与 [V13 原件](motor_v13.hex) 逐字节相同。仿真通过四方向、释放停车、自动前进、丢失回波停车和恢复测试。**V13 实车丢波恢复仍待验收。** [V12](motor_v12.hex) 可用于回退，丢波后需松开 J12 重置。

## 接线图

点击图片查看原图。面包板孔号 A6 对应 PA9，芯片 PA6 对应 J10。

![整车供电与信号](F103_01.png)

![面包板孔位](F103_02.png)

## License

[MIT License](LICENSE)
