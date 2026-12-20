# NODE-01 MicroSD SPI Continuous Logging Lab

- 日期：2026-10-14（本次连续记录实际运行）
- 项目：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino IDE
- 设备：SPI MicroSD 模块 + microSD 卡
- SPI：CS GPIO10 / MOSI GPIO11 / SCK GPIO12 / MISO GPIO13
- 参数：每 `200 ms` 计划写入一行，目标 `600` 行（约 `120 s`）
- 状态：**REAL TEST PASS（当时实际运行的串口截图）**
- 代码来源：`code/sd_continuous_log.ino` 是**依据原测试流程与实际输出整理的可复现实验版本**，原始烧录 `.ino` 未单独上传，**不声称两者逐行相同，也不声称整理版已单独实测**

## 1. 我在测试什么？

验证 NODE-01 在已经能使用 SPI 访问 MicroSD 的条件下，是否能完成连续存储任务：

- 挂载 SD 卡、创建 CSV 文件；
- 以 `200 ms` 为目标间隔，连续生成并写入 `600` 行测试数据；
- 每行保存 `row_index,uptime_ms,test_value`；
- 每 `5` 行调用一次 `flush()`，最后关闭文件；
- 重新打开文件，核对数据行数、行序号和可预测的测试值。

这里的 `test_value` **是程序生成的确定性测试值，不是真实传感器读数**。

## 2. 为什么项目需要这个技术？

NODE-01 后续必须将双 IMU、土壤含水状态等采样结果持续写入存储卡。基础文件读写通过后，还需要验证重复写入、文件关闭和读回的流程是否可靠。这个 Lab 用低风险的可预测数据提前验证记录链路，再进入真实传感器联合采集。

## 3. 实际观察

来自用户提供的真实串口截图 `evidence/sd_continuous_log_pass.png`（非模拟截图）：

```text
=== NODE-01 SD Continuous Log Test ===
[PASS] SD mounted.
[1] Starting continuous logging...
Rows written: 50
Rows written: 100
...
Rows written: 550
Rows written: 600
[2] File closed.
Total rows written: 600
[3] Verification completed.
Rows verified: 600
[PASS] Continuous logging verified.
=== TEST FINISHED ===
```

结论：

**REAL TEST PASS：本次持续记录实验达成 600 行写入及 600 行读回验证，程序最终打印 PASS。**

证据边界：串口输出是本次实测；在没有原始 SD 卡 CSV 和当日 `.ino` 原稿的情况下，不把重构代码的任何额外校验步骤误写成当日已验证事实。截图证明程序报告了验证通过，不能单凭截图独立审核每一行原始文件字节。

## 4. 我踩了什么坑 / 学到了什么？

### 4.1 MicroSD 挂载成功不代表持续记录一定成功

`SD.begin()` 通过只证明初始化、挂载阶段未报告失败；还要测试循环写入、文件关闭、重新打开并读回校验。不能只看到文件创建成功就认为整个记录流程通过。

### 4.2 `millis()` 生成的是运行时间，不是 UTC 时间

```cpp
uint32_t now = millis();
```

文件中的 `uptime_ms` 表示 ESP32 自启动后的毫秒计数。**这不是可信的 Unix UTC 毫秒时间戳**，正式实验不能直接当成 `timestamp_ms` 上报。

### 4.3 使用固定间隔时要考虑“追赶”问题

```cpp
if (millis() - lastSampleTime < SAMPLE_INTERVAL_MS) {
    delay(1);
    continue;
}
lastSampleTime += SAMPLE_INTERVAL_MS;
```

`+=` 维持预定的采样节拍，但如果写卡阻塞超过一个周期，程序可能出现紧接着连续执行的“追赶”记录。**设定 200 ms 并不等于已经测得每一行真实间隔都精确为 200 ms**；时间抖动、长延迟、丢采样需要另行分析。

### 4.4 用确定性值可以检查数据对应关系

```cpp
uint32_t testValue = rowIndex * 3 + 7;
```

例如 `row_index=0` 时为 `7`，`row_index=100` 时为 `307`。读回时除了检查文件有 600 行，还可以校对序号和这一列的预期值；这比只计算非空行数更有意义。

### 4.5 `snprintf()` 是将变量格式化为 CSV 文本

```cpp
snprintf(line, sizeof(line), "%lu,%lu,%lu\n", rowIndex, uptimeMs, testValue);
```

含义是将三列数字用逗号隔开并换行；实际代码里需要注意格式符与参数类型匹配、缓冲区容量以及返回长度是否合法。

### 4.6 `flush()` 不是突然断电零丢失的保证

每 5 行 `flush()` 是本轮测试的缓冲刷新策略，并不能保证写卡过程中突然掉电后文件系统或最近数据完整。正式系统需要另做断电/重启恢复测试。

## 5. 本次接线

| MicroSD SPI 模块 | ESP32-S3 |
|---|---|
| CS | GPIO10 |
| MOSI | GPIO11 |
| SCK | GPIO12 |
| MISO | GPIO13 |
| GND | GND |
| VCC | 使用之前**已成功测试的模块供电方式**；具体电压须核对模块规格，本文不猜测 |

**安全说明：**先前 MicroSD 模块曾发生 VCC/GND 接反、明显发热的情况；重新接线务必断电并复核极性。不要将板载稳压模块与裸卡座的供电要求混为一谈。

### 复现方法（用于重新整理的代码）

1. 先备份卡内现有 `/sd_continuous_test.csv`，因为程序会删除同名旧文件。
2. 核对 SPI 连线和 MicroSD 供电，使用 Arduino IDE 上传 `code/sd_continuous_log.ino`。
3. 打开 `115200` 波特率串口监视器，等待大约 2 分钟；如出现 `[FAIL]`，应保留现场信息，不要改写成 PASS。
4. 检查串口汇总；需要核查真实文件内容时，断电后取卡，在电脑上打开 `/sd_continuous_test.csv`。
5. 如果重新测试通过，补充**新版本**的串口截图和原始 CSV，注明对应代码版本和复现日期。

## 6. 当前未验证

- 归档代码不是当日原始烧录代码，当前未获得此版的重新测试证据；
- 本 Lab 尚未取得当次 `/sd_continuous_test.csv` 原始文件用于独立字节级检查；
- 每行记录的精确定时/实际采样抖动/时钟可信度；
- 突然掉电时最近记录保留、文件系统损坏和恢复能力；
- 持续数小时、存储空间不足、卡拔出、写入故障时的鲁棒性；
- 双 IMU 与 SD 同时工作（该项有**独立**的 `dual_imu_sd_log` 集成测试，不混为本 Lab 结果）；
- 正式实验 CSV 契约、各传感器数据有效标记和统一时间基准。

## 7. 下一步

归档 `dual_imu_sd_log` Lab：双 ICM-42688-P 实际采集六轴数据并写入 SD，共 600 行。该项应同时保留串口 PASS 截图和真实 `dual_imu_test.csv`；之后单独进行传感器静态噪声、零偏与安装姿态测试。
