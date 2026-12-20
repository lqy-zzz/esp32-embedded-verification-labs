# ICM-42688-P I2C Basic Lab

- 日期：2026-10-11
- 项目：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino
- 传感器：2 × ICM-42688-P
- I2C：SDA GPIO8 / SCL GPIO9
- IMU_TOP：0x68
- IMU_TOE：0x69
- 状态：REAL TEST PASS

## 1. 我在测试什么？

测试 ESP32-S3 能否通过 I2C：
- 扫描到真实 I2C 设备；
- 读取单颗 ICM-42688-P 的 WHO_AM_I 并确认身份；
- 读取单颗 IMU 的 Acc/Gyro 原始数据；
- 把 raw 换算成 g 和 deg/s；
- 让两颗相同型号 ICM 共用一条 I2C 总线；
- 确认两颗 IMU 分别输出自己的数据，互不串设备。

## 2. 为什么项目需要这个技术？

NODE-01 需要采集山体监测点的加速度和角速度信息。两颗 IMU 分别位于不同位置，因此需要先证明它们能同时稳定通信和输出六轴数据。

## 3. 实际观察

- IMU_TOP 扫描地址：0x68
- IMU_TOE 扫描地址：0x69
- 两颗 WHO_AM_I 均为 0x47
- 能读取 Acc/Gyro raw
- 能换算为 g 与 deg/s
- 双 IMU 同总线 Scanner 同时发现 0x68 与 0x69
- 双 IMU 联合读取时两颗数据均独立变化

结论：

REAL TEST PASS：Dual ICM-42688-P I2C communication + independent six-axis acquisition

## 4. 我踩了什么坑 / 学到了什么？

### 4.1 设备地址、寄存器地址、寄存器值不同

例如：

- 0x68 / 0x69：I2C 设备地址
- 0x75：WHO_AM_I 寄存器地址
- 0x47：WHO_AM_I 的身份值
- 0x4E：PWR_MGMT0 寄存器地址
- 0x0F：写入 PWR_MGMT0 的配置值

`writeRegister(0x68, 0x4E, 0x0F)` 可以理解为：
找到 0x68 设备 → 访问 0x4E 寄存器 → 写入 0x0F。

### 4.2 一颗 I2C 芯片内部有很多寄存器

I2C 地址负责找到芯片，寄存器地址负责找到芯片内部的具体功能或数据位置。

### 4.3 连续读取 12 byte

六轴数据从 ACCEL_DATA_X1 = 0x1F 开始连续排列。一次从 0x1F 开始读取 12 byte，可以获得 Acc XYZ + Gyro XYZ，比每次单独读 1 byte 更方便和高效。

### 4.4 两个 uint8_t 拼成 int16_t

```cpp
int16_t accelX = (int16_t)((data[0] << 8) | data[1]);
```

含义：
- `data[0] << 8`：把高字节移动到 16-bit 数据的高 8 位；
- `| data[1]`：按位 OR，把低字节合入低 8 位；
- 最终转成 `int16_t`，因为加速度和角速度需要表示正负值。

例如：

```text
0x12 << 8 = 0x1200
0x1200 | 0x34 = 0x1234
```

### 4.5 raw 转物理量

当前测试按默认量程使用：
- Accel：2048 LSB/g
- Gyro：16.4 LSB/(deg/s)

因此：
- accel_g = accel_raw / 2048
- gyro_dps = gyro_raw / 16.4

### 4.6 为什么保留 raw

保留 raw 可以：
- 区分采集异常与换算错误；
- 后续修改标定或灵敏度参数时重新计算；
- 避免因为换算规则变化而重做实验；
- 为后续数据分析保留最接近传感器输出的证据。

### 4.7 两颗相同 IMU 如何共用同一条总线

两颗共用：
- SDA → GPIO8
- SCL → GPIO9

在这块模块的 I2C 模式下，`AD0/MISO` 复用脚实际作为 AD0 地址选择：
- IMU_TOP：AD0 → GND → 0x68
- IMU_TOE：AD0 → 3V3 → 0x69

两颗 CS 均拉高到 3.3V 以使用 I2C 模式。

### 4.8 Scanner 扫描范围

普通 7-bit 设备扫描范围使用：

```cpp
for (uint8_t address = 0x08; address <= 0x77; address++)
```

避免把保留地址区域当成普通设备。

## 5. 本次接线

### IMU_TOP
- VCC → 3V3
- GND → GND
- SDA/MOSI → GPIO8
- SCL/SCLK → GPIO9
- CS → 3V3
- AD0/MISO → GND
- INT1 → 本次未接
- 地址：0x68

### IMU_TOE
- VCC → 3V3
- GND → GND
- SDA/MOSI → GPIO8
- SCL/SCLK → GPIO9
- CS → 3V3
- AD0/MISO → 3V3
- INT1 → 本次未接
- 地址：0x69

## 6. 当前未验证

- INT1
- FIFO
- 两颗 IMU 严格同步采样
- 零偏与温漂标定
- 最终 ODR / 量程选择
- 长时间稳定性
- 正式场景安装后的坐标系定义

## 7. 下一步

优先转 ADS1115 + SEN0193，再进入双 IMU + 三路 Soil + SD 联合采集。
