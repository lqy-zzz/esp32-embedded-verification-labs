# ESP32-S3 Wi-Fi Reconnect Lab

- 日期：2026-10-09
- 项目关联：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino
- 状态：REAL TEST PASS（断线检测 + 周期重试 + 网络恢复后重连）
- 已观察到的问题：重复调用 `WiFi.begin()` 时出现 `wifi:sta is connecting, return error`
- 代码：待本人放入 `NODE-WIFI-RECONNECT/NODE-WIFI-RECONNECT.ino`

> 本 Lab 只验证：ESP32-S3 已连接 Wi-Fi 后，网络中途断开时能否检测断线、周期性尝试恢复，并在网络恢复后重新连接。
> 本 Lab 不等于正式网络重连策略已经完成。

## 1. 我在测试什么？

我在测试 ESP32-S3 的网络重连能力。

具体包括：

- ESP32-S3 能先完成初始 Wi-Fi 连接
- 网络断开后能检测到 `[DISCONNECTED]`
- 断线后按一定时间间隔尝试重新连接
- 网络恢复后能够再次进入连接状态
- 重连成功后重新读取 IP 地址和 RSSI

## 2. 为什么需要这个技术？

因为我们的项目部署场景在山地，网络条件可能受到天气、地形和现场环境影响。

NODE-01 不能假设 Wi-Fi 会一直稳定在线。如果网络中途断开，设备需要能够发现断线，并尝试恢复连接，而不是一直停留在错误状态或只能靠人工重启。

## 3. 我观察到了什么？

真实测试流程中：

1. ESP32-S3 先成功连接到 Wi-Fi。
2. 手动断开网络后，程序输出：
   `[DISCONNECTED]`
3. 程序随后周期性输出：
   `[RETRY] Trying Wi-Fi again...`
4. 网络重新恢复后，程序最终输出：
   `[RECONNECTED] Wi-Fi connected again.`
5. 重连成功后读取到：
   - IP：`192.168.192.192`
   - RSSI：`-28 dBm`

对应证据：

`evidence/reconnect_test.png`

这说明本次实验中：

- `wasConnected` 能用于识别“连接 → 断开”和“断开 → 连接”的状态变化
- 程序没有因为断网而停止运行
- 断线后会继续尝试恢复连接
- 网络恢复后能够重新连上，并重新获得 IP / RSSI

另外，测试中还真实观察到一条底层日志：

`wifi:sta is connecting, return error`

这条现象说明当前重试逻辑仍然有可以改进的地方。

## 4. 我踩了什么坑？

### 4.1 全局变量需要有单一职责

本 Lab 中主要用了两个长期状态变量：

- `wasConnected`：只负责记录“上一次检查时 Wi-Fi 是否连接”
- `lastReconnectTime`：只负责记录“上一次发起重连尝试的时间”

这次进一步确认了：一个变量最好只承担一个明确作用，不要混合多个时间或状态含义，否则逻辑很容易变乱。

### 4.2 我开始理解“当前状态”和“状态变化”的区别

如果只写：

`WiFi.status() != WL_CONNECTED`

那么程序只能知道“现在没连接”。

加入 `wasConnected` 后，可以比较：

- 上一次：连接
- 这一次：断开

从而只在真正发生状态变化时输出一次 `[DISCONNECTED]`。

同样：

- 上一次：断开
- 这一次：连接

才输出 `[RECONNECTED]`。

所以本 Lab 不只是查询当前状态，而是在检测状态变化。

### 4.3 `WiFi.begin()` 返回，不代表连接流程已经结束

实验中出现：

`wifi:sta is connecting, return error`

当前理解是：

`WiFi.begin(ssid, password)` 用于发起 Wi-Fi 连接流程，但函数调用返回后，不代表底层连接过程已经完成。

当前程序每隔 5 秒再次调用一次 `WiFi.begin()`。

如果上一轮底层连接仍在进行，这时又发起一次新的连接请求，就可能出现：

`wifi:sta is connecting, return error`

所以：

**“调用了重连函数” != “上一轮连接过程已经结束”**

这和前面的经验一致：

**“发起操作” != “系统已经达到目标状态”**

### 4.4 当前 5 秒重试策略只是实验级实现

本 Lab 的重点是先验证：

- 断线检测
- 周期重试
- 网络恢复后重新连接

当前还没有实现完整的正式重连状态机。

正式 NODE-01 网络模块后续可以继续考虑：

```text
DISCONNECTED
    ↓
START_CONNECT
    ↓
CONNECTING
    ├── 成功 → CONNECTED
    └── 超时 → RETRY_WAIT
                   ↓
                 再试
```

也可以根据项目需要再学习 Wi-Fi Event、连接状态机或更合理的 backoff。

目前不因为这个问题阻塞项目推进，但必须保留这条真实错误证据，不能把当前实现说成“完全没有问题”。

## 本次实验的状态流

```text
初始连接成功
    ↓
CONNECTED
    ↓
网络断开
    ↓
DISCONNECTED
    ↓
每隔一段时间 RETRY
    ↓
网络恢复
    ↓
RECONNECTED
    ↓
重新获得 IP / RSSI
```

## 当前结论

**REAL TEST PASS：Disconnect Detection + Retry + Reconnect**

但附带一个已经观察到的工程问题：

**5 秒周期重复调用 `WiFi.begin()` 可能与仍在进行的底层连接过程重叠。**

因此，当前 Lab 可以收尾，但正式固件中的重连策略仍需要后续改进。

## 下一步

Wi-Fi 基础目前已经完成：

1. `wifi_scan`
2. `wifi_connect`
3. `wifi_reconnect`

下一步可以继续网络模块验证。

优先建议：
- 先验证设备是否真的能访问网络 / 服务端
- 再进入 MQTT 连接与消息传输

仍然保持“一次只验证一个问题”的原则。
