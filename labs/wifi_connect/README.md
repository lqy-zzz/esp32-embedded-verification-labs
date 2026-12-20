# ESP32-S3 Wi-Fi Connect Lab

- 日期：2026-10-09
- 项目关联：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino
- 状态：REAL TEST PASS（仅限指定 Wi-Fi 连接、IP/RSSI 读取与连接超时路径）
- Arduino-ESP32 版本：TBD（后续补充）
- 代码：待本人放入 `NODE-WIFI-CONNECT/NODE-WIFI-CONNECT.ino`

> 本 Lab 只验证：ESP32-S3 能否连接指定 Wi-Fi，并在连接失败时通过超时机制退出等待。
> 它不等于“互联网访问已通过”，也不等于“MQTT 已通过”。

## 1. 我在测试什么？

我在测试 ESP32-S3 是否可以连接网络，以及连接失败时会不会跳出等待循环。

本次验证包含两个路径：

- 正确网络配置：尝试连接指定 Wi-Fi，连接成功后读取 IP 地址和 RSSI。
- 错误密码：连接无法完成时，不无限卡在 `while` 中，而是在约 15 秒后进入 timeout 分支。

## 2. 为什么需要这个技术？

因为后面需要 ESP32 连接网络传送数据。

NODE-01 后续如果要进行网络数据上传，首先需要完成最基础的 Wi-Fi 连接。因此在进入 MQTT 等更上层功能之前，先独立验证 Wi-Fi 连接成功路径和失败超时路径。

## 3. 我观察到了什么？

### 正向测试：连接成功

实际运行结果：

- ESP32-S3 成功连接到目标 Wi-Fi。
- 程序进入 `[PASS]` 分支。
- 获取到本地 IP：`192.168.1.102`
- 当前连接 RSSI：`-48 dBm`
- 程序正常运行到 `=== TEST FINISHED ===`

对应证据：

`evidence/connect_success.png`

这说明本次实验中，ESP32-S3 可以完成指定 Wi-Fi 的连接，并能读取本机 IP 和当前连接信号强度。

### 反向测试：错误密码 / 连接失败

使用错误密码后，程序持续等待一段时间，然后输出：

`Wi-Fi connection timeout.`

并继续执行到：

`=== TEST FINISHED ===`

对应证据：

`evidence/connect_timeout.png`

这说明连接失败时，程序没有无限停留在等待循环中，而是通过超时条件退出并进入失败路径。

### 当前能下的结论

本次已经真实验证：

- 能发起指定 Wi-Fi 连接
- 正确配置时能连接成功
- 连接成功后能读取本地 IP
- 能读取当前连接 RSSI
- 连接失败时能通过 timeout 跳出等待循环

本次没有验证：

- 网络中途断开后的处理
- 自动重连
- 互联网访问
- DNS
- MQTT
- 长时间网络稳定性
- 多任务环境下 Wi-Fi 等待对其他任务的影响

所以本 Lab 的结论是：

**Wi-Fi Connect + IP/RSSI + Timeout Path：REAL TEST PASS**

不能写成“NODE-01 网络通信全部通过”。

## 4. 我踩了什么坑？

### 4.1 `WiFi.status()` 返回的是状态值，不是布尔值

一开始我把 `WiFi.status()` 当成了类似 `true / false` 的结果，因此写过类似：

`!WiFi.status()`

但这里返回的是 Wi-Fi 当前状态，因此需要明确比较：

`WiFi.status() != WL_CONNECTED`

或者：

`WiFi.status() == WL_CONNECTED`

这次让我意识到：嵌入式 API 返回“状态值”时，不能想当然地按布尔值处理，需要先弄清楚返回值的含义。

### 4.2 `WL_CONNECTED` 拼写错误

我一开始写成过：

`WL-CONNECTED`

正确的是：

`WL_CONNECTED`

下划线和减号在 C/C++ 里意义完全不同。`WL-CONNECTED` 会被解释成减法表达式，而不是一个状态常量。

### 4.3 `startTime` 一开始承担了两个职责

一开始我使用同一个 `startTime`：

- 既想记录“开始连接的时间”
- 又想用它记录“上一次打印 `.` 的时间”

这样会让 15 秒总超时被反复改变，逻辑变乱。

本 Lab 最终采用更简单的方法：

- `startTime` 只记录连接开始时刻
- `millis() - startTime < 15000` 判断是否超时
- 循环里用 `delay(500)` 控制打印间隔

因为这个程序只是独立验证 Wi-Fi 连接，目前没有其他任务需要同时运行，所以暂时接受 `delay(500)` 的阻塞。

以后进入真正的 NODE-01 多任务程序，如果 Wi-Fi 等待会影响传感器采样、SD 写入或其他任务，再改成非阻塞计时或任务化处理。

### 4.4 `WiFi.localIP()` 和 `WiFi.RSSI()` 不需要传入参数

我一开始尝试给：

- `WiFi.localIP()`
- `WiFi.RSSI()`

传入 SSID。

后来确认，这两个函数读取的是当前 Wi-Fi 连接对应的信息，因此这里不需要传入 SSID。

## 本次实验的控制流程理解

```text
WiFi.begin()
    ↓
记录 startTime
    ↓
while：
    WiFi 还未连接
    AND
    尚未超过 15 秒
    ↓
等待并打印进度
    ↓
退出 while
    ↓
再次读取 WiFi.status()
    ↓
已连接 → PASS → 读取 IP / RSSI
未连接 → TIMEOUT → FAIL PATH
```

## 当前对 `delay(500)` 的处理原则

这次 Lab 是简单、独立的 Wi-Fi 连接测试，因此 `delay(500)` 不会妨碍实验目标。

暂时不为了“写得更高级”而引入额外的非阻塞计时逻辑。

后续当 NODE-01 需要同时执行传感器采样、存储、通信等任务时，如果 `delay()` 开始影响系统运行，再针对项目需要学习和改进。

## 下一步

完成本 Lab 后，Wi-Fi 基础验证已经包括：

1. Wi-Fi Scan
2. Wi-Fi Connect
3. Connect Timeout

下一阶段可以继续做网络模块验证，但仍保持“一次只验证一个问题”的原则。

优先候选：

`Wi-Fi Disconnect / Reconnect`

目标是验证：

- 已连接后主动断开时程序能识别状态变化
- 网络恢复后能否重新连接

MQTT 暂时继续放在更后面。
