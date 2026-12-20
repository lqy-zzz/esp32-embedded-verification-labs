# NODE-01 Dual ICM-42688-P + MicroSD Logging Lab

- 日期：2026-10-14（本轮实测阶段）
- 项目：智哨防灾 / NODE-01
- 平台：ESP32-S3（Arduino IDE）
- 设备：2 × ICM-42688-P + SPI MicroSD
- I²C：SDA GPIO8 / SCL GPIO9；IMU_TOP `0x68`，IMU_TOE `0x69`
- SPI：CS GPIO10 / MOSI GPIO11 / SCK GPIO12 / MISO GPIO13
- 配置：每约 `200 ms` 记录一行，计划 `600` 行
- 状态：**REAL TEST PASS（双 IMU 读取 + SD 记录基础集成）**
- 代码来源：`code/dual_imu_sd_log.ino` 根据**本次对话中提供的完整 Arduino 测试程序**整理；当时成功烧录的 `.ino` 原文件未另行上传，因此**不是从设备/固件提取出的原稿，也没有对该归档副本重新烧录验证**。

## 1. 我在测试什么？

验证已经能够单独工作的两颗 ICM-42688-P 与 MicroSD 能否在**NODE-01 当前整板接线状态**下一起工作：

- 检查两颗 IMU 的 `WHO_AM_I=0x47`，写入 `PWR_MGMT0=0x0F` 并读取真实六轴数据；
- 由 ESP32 通过 I²C 读取两颗 IMU，通过 SPI 写入 SD；
- 每约 200 ms 存储一行，每行包含序号、ESP32 运行毫秒及两颗 IMU 各 6 轴；
- 完成 600 行后，关闭文件并重新打开，核对非空数据行数；
- 将实际 CSV 导出电脑，检查行数、缺值、时间差与传感器数值量级。

**注意**：这次写卡用的是两颗 IMU 的**真实传感器读数**；它与上一 Lab `sd_continuous_log` 中的模拟数值不同。

## 2. 为什么项目需要这个技术？

NODE-01 后续需要在同一设备上采集多种传感器数据，并将其可靠保存。单独测试 I²C 和 SD 都通过，并不意味着二者在集成状态下一定能稳定运行。

这次先用两颗 IMU 与 SD 做短时间集成演练，再逐步加入 ADS1115 / 土壤传感器等设备。**测试 CSV 不是正式实验交付 CSV**：正式格式还有 `run_id`、可信 UTC `timestamp_ms`（条件满足时）、土壤、流量、雨级、标签与配套 Metadata/Notes 等要求。

## 3. 实际观察

真实串口输出见 `evidence/dual_imu_sd_pass.png`：

```text
[INFO] Rows written: 50
[INFO] Rows written: 100
...
[INFO] Rows written: 600

=== WRITE SUMMARY ===
Rows written: 600
Failed IMU reads: 0
Failed writes: 0
Rows read back: 600
[PASS] Dual IMU + SD integration test.
=== TEST FINISHED ===
```

真实 CSV：`evidence/dual_imu_test.csv`，由用户直接从 SD 卡导出并提供。计算复核结果：

| 项目 | 文件结果 | 判断 |
| --- | --- | --- |
| CSV 数据行数 | 600 | PASS |
| 字段数 | 14 | PASS（本轮测试格式） |
| `row_index` | 0～599，不跳号 | PASS |
| 全表缺失值 | 0 | PASS |
| 相邻 `uptime_ms` | 全部为 200 ms | PASS（CSV 所记时间） |
| 首末行时间差 | 119800 ms | 与计划相符 |

本轮 CSV 表头：

```csv
row_index,uptime_ms,top_ax,top_ay,top_az,top_gx,top_gy,top_gz,toe_ax,toe_ay,toe_az,toe_gx,toe_gy,toe_gz
```

单位：加速度 `m/s²`、角速度 `°/s`。其中 `uptime_ms` 是开机后相对计时，并非 UTC Unix 毫秒。

### 本轮数据的初步量级

| 检查项 | IMU_TOP | IMU_TOE |
| --- | ---: | ---: |
| 平均加速度模长 | 9.5537 m/s² | 9.7644 m/s² |
| 最大角速度模长 | 40.091 °/s | 22.573 °/s |

**条件说明**：两颗 IMU 在本轮采集时均悬挂于线材、未固定；用户不记得期间是否存在人为扰动。所以上述角速度峰值**不能直接判定为故障**，也不能视为可靠的静态噪声/零偏测量。完整数据计算与图表见 `evidence/data_analysis.md`。

结论：

**REAL TEST PASS：双 IMU 基础读取与 MicroSD 短时间记录成功（600 行；串口失败计数为 0；CSV 可解析且行/列/间隔符合本轮目标）。**

## 4. 我踩了什么坑 / 学到了什么？

### 4.1 I²C 和 SPI 可以分别服务传感器与存储

- `Wire.begin(8, 9)`：在当前 GPIO 上建立 I²C 通信；
- `SPI.begin(12, 13, 11, 10)`：配置 SD 使用的 SPI 引脚；
- `SD.begin(10, SPI, 1000000)`：使用对应 SPI 总线尝试挂载 MicroSD。

本轮测试验证了当前接线下二者能短时间协同工作，但不代表各总线在极限负载下都已通过性能测试。

### 4.2 正确区分两颗同型号 IMU

- `0x68` / `0x69` 是不同的 I²C 从设备地址；
- `0x75` 是 ICM 的 `WHO_AM_I` 寄存器；
- 读回 `0x47` 用于确认芯片身份；
- 两颗 IMU 的 AD0/MISO 接法不同，因此能共用同一对 SDA/SCL。

### 4.3 时间基准和实际采样时刻不是同一个概念

```cpp
uint32_t now = millis();
if (now - lastSampleTime < SAMPLE_INTERVAL_MS) {
  delay(1);
  continue;
}
lastSampleTime = now;
```

此处 `now` 在先后读取 TOP、TOE **之前**获取，CSV 记录的是循环的相对运行时刻；两颗 IMU 真正的寄存器读取时刻并不完全相同。相邻 `uptime_ms` 都是 200 ms 也不代表严格硬件同步或不存在旧样本读取。

### 4.4 加速度和角速度的物理量换算

本次沿用早期基础测试所假定的灵敏度系数：

- 加速度 `2048 LSB/g`，换算 m/s² 时再乘 `9.80665`；
- 角速度 `16.4 LSB/(°/s)`。

这些系数只有在实际量程配置匹配时才准确。代码未完整写入并回读量程/ODR/滤波寄存器，所以不能把数据量级的合理性等同于标定已经通过。本次 CSV 也没有单独记录六轴原始整数 raw；正式实验建议增加 raw 辅助记录。

### 4.5 写入成功和文件内容正确是不同的验收层级

`file.write()` 返回的字节数用于检查是否发生即时短写；`file.close()` 后重新读取可以检查文件行数。**但本次固件读回只统计非空行，没有逐列对照每个值。**

通过导出的实际 CSV，进一步在电脑上验证了 14 列、600 行、无空值、序号连续和记录时间连续。这仍然不是断电完整性验证。

### 4.6 SD 卡供电不能只凭模块外观猜测

此前 MicroSD 模块出现过供电接反、明显发热和供电不足导致挂载失败的情况；在本轮实验之前已经纠正接线并成功完成基础读写。以后严格先核对模块实际 VCC/GND 标识、供电规格、共地和逻辑电平，禁止带电改线。

### 4.7 传感器未固定会影响对“异常峰值”的解释

悬挂线材受拉扯时会使 IMU 摆动或扭转。测试期间是否触碰未知，故本轮只用于集成连通/记录验证，不用作正式静态零偏/噪声标定，也不为它附加滑坡事件标签。

## 5. 本次接线

| 模块 | 电源与接口 | 地址或引脚 |
| --- | --- | --- |
| IMU_TOP | 3V3/GND、SDA/SCL、CS 拉高、AD0 接地 | I²C `0x68` |
| IMU_TOE | 3V3/GND、SDA/SCL、CS 拉高、AD0 接 3V3 | I²C `0x69` |
| 两颗 IMU 共用 | SDA/SCL | ESP32-S3 GPIO8/GPIO9 |
| MicroSD | VCC/GND 依实测成功的模块规格供电、SPI | CS10, MOSI11, SCK12, MISO13 |

MicroSD 模块可能含稳压/电平转换器，因此**不可未经核对就一律假定 VCC 只能接 3.3V**。本 Lab 未对卡座电源与各引脚实际电压留存测量记录。

## 6. 当前未验证

- 实际量程/ODR/数字滤波配置寄存器的回读与复现性；
- 双 IMU 的硬件严格同步、各自采样时间戳/样本年龄和丢样识别；
- 传感器静态零偏、噪声、温漂与姿态标定；
- 真实运动输入和数据响应的定量对应；
- 每条 raw 整数的额外留存；
- MicroSD 掉电恢复、供电跌落、写卡长期运行、真实字节级读回比对；
- 正式实验统一 20 列 CSV、同步 UTC 时间、校准 Metadata / Experiment Notes；
- 三路土壤湿度、流量与雨级的真实联合记录。

## 7. 下一步

1. **保存**这次 CSV 原件、串口截图、统计结果；不要因为后续测试把原件覆盖掉。
2. 将两颗 IMU 固定在稳定且绝缘的表面、朝向一致且无拉扯时，再开展静态测试；本次悬挂数据不作为静态标定基准。
3. 待接线工具到位，完成 ADS1115 已知电压核查、三路 SEN0193 采集与 SANDBOX-01 水泵/流量/急停分级测试。
4. 进入后续正式实验前，按项目共享契约准备规范的 CSV、时间来源、样本有效性与元数据。
