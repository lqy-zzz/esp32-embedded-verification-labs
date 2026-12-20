# Evidence

## reconnect_test.png

真实 Wi-Fi 重连测试截图。

可观察到：

- 初始连接成功：
  `[CONNECTED] Initial Wi-Fi connection established.`
- 网络断开：
  `[DISCONNECTED]`
- 周期性重试：
  `[RETRY] Trying Wi-Fi again...`
- 底层出现：
  `wifi:sta is connecting, return error`
- 网络恢复后：
  `[RECONNECTED] Wi-Fi connected again.`
- 重连后的 IP：
  `192.168.192.192`
- 重连后的 RSSI：
  `-28 dBm`

说明：

本截图证明了断线检测、周期重试和网络恢复后重新连接的主路径。

同时，它也保留了当前实现中的真实问题：
重复调用 `WiFi.begin()` 时，可能遇到底层仍处于 connecting 状态。
