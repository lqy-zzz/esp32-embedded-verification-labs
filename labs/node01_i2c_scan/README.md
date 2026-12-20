# NODE-01 Full I2C Bus Scanner Lab

- 日期：2026-10-14
- 项目：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino
- 设备：2 × ICM-42688-P + ADS1115
- I2C：SDA GPIO8 / SCL GPIO9
- IMU_TOP：0x68
- IMU_TOE：0x69
- ADS1115：0x48
- 状态：REAL TEST PASS（I2C 地址应答）

## 1. 我在测试什么？

测试 NODE-01 在当前整板接线状态下，ESP32-S3 能否通过同一条 I2C 总线扫描到：

- ADS1115（0x48）；
- IMU_TOP（0x68）；
- IMU_TOE（0x69）。

确认三种预期地址均能响应，且扫描没有发现额外地址。本实验只检查地址应答，不读取各设备的测量寄存器。

## 2. 为什么项目需要这个技术？

NODE-01 需要两颗 IMU 与 ADS1115 共用 SDA GPIO8 / SCL GPIO9。整板接好后重新扫描，可以排查地址冲突、接线导致的通信异常等基础问题，为后续联合采集提供前置验证。

## 3. 实际观察

串口监视器实际输出的关键内容：

```text
=== NODE-01 Full I2C Bus Scanner ===
[1] Scanning I2C bus...
[FOUND] I2C device at 0x48  -> ADS1115
[FOUND] I2C device at 0x68  -> IMU_TOP
[FOUND] I2C device at 0x69  -> IMU_TOE

[2] Devices found = 3
[INFO] Expected NODE-01 device count reached.
=== TEST FINISHED ===
```

结论：

**REAL TEST PASS：当前整板接线状态下，预期的三个 I2C 地址均有设备应答。**

说明：仅发现地址不能单独证明设备型号、寄存器读取、ADC 转换或 IMU 六轴测量全部正常。设备名称是根据已知接线和地址标注的。

## 4. 我踩了什么坑 / 学到了什么？

### 4.1 I2C Scanner 验证的是地址应答

`Wire.beginTransmission(address)` 与 `Wire.endTransmission()` 用于尝试与目标地址通信；当 `endTransmission()` 返回 `0` 时，本次寻址收到正常应答。

### 4.2 地址相同会造成冲突

两颗相同型号的 ICM-42688-P 通过 AD0 选择不同地址：IMU_TOP 为 `0x68`，IMU_TOE 为 `0x69`。ADS1115 当前地址为 `0x48`，三者不冲突。

### 4.3 Scanner 不等于传感器功能测试

发现 `0x48` 不等于 ADS1115 已知电压转换准确；发现 `0x68`、`0x69` 不等于 IMU 的量程、ODR、零偏、时间同步均已验证。后续应分别测试。

### 4.4 Scanner 使用普通 7-bit 地址范围

```cpp
for (uint8_t address = 0x08; address <= 0x77; address++)
```

扫描避开了常见的保留地址区间。

## 5. 本次接线

### ESP32-S3 I2C 总线

- SDA → GPIO8
- SCL → GPIO9
- 三个 I2C 设备与主板共地

### IMU_TOP

- 供电：3V3 / GND
- SDA、SCL：接共享 I2C 总线
- AD0/MISO → GND → 地址 `0x68`
- I2C 模式下 CS 拉高至 3V3

### IMU_TOE

- 供电：3V3 / GND
- SDA、SCL：接共享 I2C 总线
- AD0/MISO → 3V3 → 地址 `0x69`
- I2C 模式下 CS 拉高至 3V3

### ADS1115

- 供电和 GND：按当前已验证的主板接线
- SDA、SCL：接共享 I2C 总线
- 检测地址：`0x48`
- 模拟输入端本次未进行已知电压验证

### MicroSD

MicroSD 仍与 NODE-01 主板相连（SPI 总线）；本实验没有通过 Scanner 检查 SPI 设备。

## 6. 当前未验证

- 三个 I2C 设备长期同时通信的稳定性（本实验仅进行一次地址扫描）
- ADS1115 的 ADC 精度、PGA 设置及三路土壤传感器
- IMU 的零偏、温漂、最终量程、ODR、FIFO、INT1
- 设备故障、热插拔、异常总线情况下的恢复能力

## 7. 下一步

本次扫描 PASS 后，保留代码和串口截图；后续通过独立实验进一步验证 ADS1115、双 IMU 与 MicroSD 的联合数据采集。已经做过的测试应分别存入各自 Lab，避免把不同验证结论合并。

## 8. 证据与代码归档

建议目录：

```text
node01_i2c_scan/
├── code/
│   └── node01_i2c_scan.ino
├── evidence/
│   └── i2c_scan_pass.png
└── README.md
```

- `code/`：保存本次实际上板运行的扫描程序。
- `evidence/`：保存显示三个地址及 `Devices found = 3` 的原始串口截图。
- 本 README 描述的是已观察到的结果；尚未实际进行的验证不标为 PASS。
