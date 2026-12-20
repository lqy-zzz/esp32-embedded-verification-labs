# ESP32-S3 Wi-Fi Scan Lab

- 日期：2026-10-09
- 项目关联：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino
- 状态：REAL TEST PASS（仅限 Wi-Fi 扫描与目标 SSID 查找）
- Arduino-ESP32 版本：TBD（后续补充）
- 代码：待本人放入 `NODE-WIFI-SCAN/NODE-WIFI-SCAN.ino`

> 本 Lab 只验证一个小问题：ESP32-S3 能否扫描附近 Wi-Fi，并根据 SSID 判断目标网络是否存在。
> 它不等于“已经联网”，也不等于“MQTT 已经通过”。

## 1. 我在测试什么？

我在测试 ESP32-S3 的 Wi-Fi 扫描功能。

除了能否扫描出附近网络，我还在扫描结果中加入了一个目标 SSID 的判断：
- 扫描到目标 SSID 时，输出“目标网络找到”
- 扫描完成但没有目标 SSID 时，输出“目标网络没有找到”

## 2. 为什么需要这个技术？

因为 NODE-01 后面需要连接网络传送数据。

在真正进行 Wi-Fi 连接、获取 IP、MQTT 数据上传之前，先验证 ESP32-S3 的 Wi-Fi 扫描功能，可以确认最基础的无线扫描链路能够工作，也让我先熟悉 Arduino-ESP32 Wi-Fi 库的基本接口。

## 3. 我观察到了什么？

### 正向测试：目标存在

目标 SSID：`206`

实际扫描中程序报告发现 15 个网络；扫描结果中出现了：

`SSID: 206 | RSSI: -52 dBm | Channel: 6`

程序进入了“目标网络找到”的分支。

这说明：
- ESP32-S3 能实际扫描到附近 Wi-Fi
- 能读取扫描结果中的 SSID、RSSI 和 Channel
- 我加入的目标 SSID 比较逻辑在“目标存在”时能工作

对应证据：`evidence/target_found_excerpt.txt`

### 反向测试：目标不存在

目标 SSID：`YOUR_TARGET_SSID`

实际扫描中程序报告发现 7 个网络，但扫描列表里没有 `YOUR_TARGET_SSID`，最终输出：

`目标网络没有找到！`

并执行到了：

`=== TEST FINISHED ===`

这说明“扫描成功但目标不存在”的分支也实际跑通了。

对应证据：`evidence/target_not_found.png`

### 当前能下的结论

本次已经真实验证：
- Wi-Fi STA 模式可以启用
- ESP32-S3 可以扫描附近网络
- 可以读取 SSID / RSSI / Channel
- 目标 SSID 存在时能识别
- 目标 SSID 不存在时能给出未找到结果

本次没有验证：
- 连接到 Wi-Fi
- DHCP / 获取 IP
- 断线重连
- MQTT
- 网络稳定性、延迟和吞吐量

所以本 Lab 的结论是“Wi-Fi 扫描与目标查找通过”，不能写成“Wi-Fi 网络通信全部通过”。

## 4. 我踩了什么坑？

### 4.1 不清楚 WiFi 库函数的参数和返回值

一开始能看懂程序的大部分控制流程，但对 Wi-Fi 库接口不熟。

本次接触到的主要接口包括：

- `WiFi.mode(WIFI_STA)`：设置 Wi-Fi 为 STA（客户端）模式
- `WiFi.disconnect(false, false)`：断开已有连接，但不关闭 Wi-Fi，也不删除已保存配置
- `WiFi.scanNetworks()`：扫描附近网络；正常时返回扫描结果数量，异常时可能返回负值
- `WiFi.SSID(i)`：获取第 i 条扫描结果的 SSID，返回 Arduino `String`
- `WiFi.RSSI(i)`：获取信号强度
- `WiFi.channel(i)`：获取信道
- `WiFi.scanDelete()`：释放本轮扫描结果占用的资源

目前只要求理解这些接口在本实验里的行为，不需要现在深入 Wi-Fi 库内部实现。

### 4.2 `String` 和 `char` / C 字符串不同

我原来写过类似：

`String scan_wifi2[] = WiFi.SSID(i);`

这里的 `[]` 表示数组，但 `WiFi.SSID(i)` 返回的是一个 `String` 对象，所以应当用单个 `String` 对象接收。

另外，C 风格字符串需要以 `\0` 作为结束标记。写成：

`const char scan_wifi1[] = "206";`

时，编译器会自动补上结尾的 `\0`。

### 4.3 忘记字符串初始化和类型转换

`strcmp()` 比较的是 C 风格字符串。

`WiFi.SSID(i)` 得到的是 Arduino `String`，所以在交给 `strcmp()` 前需要通过：

`scan_wifi2.c_str()`

把它转换为可以交给 C 字符串函数读取的形式。

### 4.4 `strcmp()` 的返回值不是布尔值

`strcmp(a, b) == 0` 才表示两个字符串内容相同。

所以判断目标 SSID 时应当理解为：

`strcmp(scan_wifi1, scan_wifi2.c_str()) == 0`

### 4.5 标记变量的声明位置 / 作用域

我使用 `targetFound` 保存“这一轮扫描中是否曾经找到过目标网络”。

如果它只声明在 `else { ... }` 内部，那么离开这个代码块后就不能再使用。

因此它需要声明在后面的最终判断也能访问到的位置。

另外，一旦某一条结果匹配，就把它设为 `true`；后面的网络不匹配时不能再把它改回 `false`，因为这个变量表达的是“本轮是否曾经找到过”。

## 本次实验的数据流理解

```text
启用 STA 模式
    ↓
扫描附近网络
    ↓
得到 networkCount
    ↓
逐条读取 SSID / RSSI / Channel
    ↓
SSID 与目标字符串比较
    ↓
targetFound 记录“是否曾找到过”
    ↓
输出最终结果
    ↓
释放扫描结果
```

## 下一步

下一个 Wi-Fi Lab 单独验证：

`Wi-Fi Connect → 连接指定网络 → 限时等待 → 获取 IP / 超时失败`

暂时不在这个扫描 Lab 里继续堆 MQTT、自动重连等功能。
