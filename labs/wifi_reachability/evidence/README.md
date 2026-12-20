# Evidence

## reachability_positive_negative.png

同一张串口截图中包含两组真实实验。

### 第一组：有互联网
- Wi-Fi connected
- IP：`192.168.192.192`
- `Connecting to example.com:80`
- `[PASS] External server reachable.`

实验条件：手机热点开启，手机具备上游互联网连接。

### 第二组：无互联网
- Wi-Fi connected
- IP：`192.168.192.192`
- `Connecting to example.com:80`
- `[FAIL] External server unreachable.`

实验条件：手机热点开启，但移动数据关闭，手机自身也不连接其他网络。

这份证据说明：

局域网 Wi-Fi 连接和本地 IP 可以继续存在，但外部 TCP 可达性依赖热点是否拥有有效的上游网络。
