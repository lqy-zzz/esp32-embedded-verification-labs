# ESP32-S3 Network Reachability Lab

- 日期：2026-10-10
- 项目关联：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino
- 状态：REAL TEST PASS（Wi-Fi 局域网接入 + 外部 TCP 可达性正反向验证）
- 代码：待本人放入 `NODE-WIFI-REACHABILITY/NODE-WIFI-REACHABILITY.ino`

> 本 Lab 只验证：ESP32-S3 连接到手机热点这个局域网后，能否进一步建立到外部服务器的 TCP 连接。
> 本 Lab 不等于 HTTP、MQTT 或云端数据上传已经通过。

## 1. 我在测试什么？

我在测试 ESP32-S3 通过 Wi-Fi 连接到手机热点这个局域网后，能不能进一步通过 TCP 连接到外部服务器。

测试目标服务器：

`example.com:80`

本次重点不是读取网页内容，而是判断：
- Wi-Fi 是否已连接
- ESP32 是否获得本地 IP
- 是否能够建立到外部服务器的 TCP 连接

## 2. 为什么需要这个技术？

因为 ESP32 后面需要把数据传到华为昇腾开发板所在的边缘 AI 层。

如果 NODE-01 只能连接到一个局域网，但无法到达后续服务器或边缘节点，那么更上层的数据传输协议也无法正常工作。

因此在继续做 MQTT / HTTP 等应用层通信之前，先独立确认基础网络可达性。

## 3. 我观察到了什么？

### 场景 A：热点开启，手机有互联网

实验条件：
- 手机热点开启
- 手机移动数据开启
- ESP32 连接该热点

实际结果：
- Wi-Fi 连接成功
- ESP32 获得本地 IP：`192.168.192.192`
- `client.connect("example.com", 80)` 成功
- 输出：`[PASS] External server reachable.`

这说明在这个实验条件下：

`ESP32 → 手机热点 → 互联网 → 外部服务器`

这条路径可以建立 TCP 连接。

### 场景 B：热点开启，但手机没有任何上游互联网

实验条件：
- 手机热点开启
- 手机移动数据关闭
- 手机自身不再连接其他 Wi-Fi / 网络
- ESP32 仍连接该热点

实际结果：
- Wi-Fi 仍然连接成功
- ESP32 仍然获得本地 IP：`192.168.192.192`
- `client.connect("example.com", 80)` 失败
- 输出：`[FAIL] External server unreachable.`

这说明：

**连接到 Wi-Fi / 获得本地 IP，不等于一定能够访问互联网。**

手机热点本身仍然可以组成一个局域网，所以 ESP32 与手机热点之间的局域网连接仍然成立；但是手机没有上游互联网后，ESP32 无法继续建立到 `example.com:80` 的外部 TCP 连接。

对应证据：

`evidence/reachability_positive_negative.png`

## 4. 我踩了什么坑？

### 4.1 有副作用的函数不要为了判断而重复调用

例如：

`client.connect(host, port)`

不是单纯“查询一个状态”，它会真正发起一次 TCP 连接尝试。

因此更合适的方式是只调用一次，并保存结果：

```cpp
bool connected = client.connect(host, port);
```

然后再根据 `connected` 判断后续行为。

这让我进一步理解：

**复杂调用如果会产生实际动作，尽量只调用一次，并用变量保存结果。**

### 4.2 之前只知道 Wi-Fi 这个名字，但没有把它放进完整网络链路中理解

这次开始建立下面这条基础认识：

```text
Wi-Fi
  ↓
IP
  ↓
DNS（使用域名时）
  ↓
TCP
  ↓
HTTP / MQTT 等应用层协议
```

当前不要求把所有网络协议一次学完，但项目推进到哪一层，就补齐当前会影响理解和调试的协议知识。

### 4.3 第一次反向测试的实验条件不干净

第一次测试时：
- 手机移动数据虽然关闭
- 但手机自身仍然连接着另一个 Wi-Fi 网络

因此热点仍可能通过手机已有的上游网络访问互联网，ESP32 的 TCP 连接仍然成功。

重新测试时，把手机的移动数据和其他网络连接都关闭，只保留热点局域网，才得到预期的反向结果。

这次让我确认：

**当实验结果与预期不一致时，不要先改代码，要先检查实验条件是否真的成立。**

### 4.4 DHCP 的作用

这里应当是 `DHCP`，不是 `DNFC`。

手机热点通常会通过 DHCP 给 ESP32 分配局域网参数，例如：
- 本地 IP
- 网关
- DNS 等

所以即使手机已经没有互联网，热点本身仍然可以给 ESP32 分配一个局域网 IP。

因此下面两件事可以同时成立：

```text
Wi-Fi connected
有本地 IP
```

但：

```text
外部 TCP connect 失败
```

这并不矛盾。

## 为什么关闭手机流量后，ESP32 仍然显示 Wi-Fi connected 和本地 IP？

因为手机热点本身就是一个局域网络。

ESP32 通过 Wi-Fi 接入热点后，局域网内部连接仍然存在，热点也仍然可以通过 DHCP 给 ESP32 分配本地网络参数。

但是当手机没有任何上游互联网连接时：

```text
ESP32
  ↓
手机热点
  ↓
X 互联网
```

外部路径被切断。

因此：
- `WiFi.status() == WL_CONNECTED` 仍然可以成立
- `WiFi.localIP()` 仍然可以得到本地 IP
- 但 `client.connect("example.com", 80)` 无法建立到外部服务器的 TCP 连接

更准确地说，不是“Wi-Fi 失效了”，而是：

**局域网仍然正常，但没有可用的上游互联网路由。**

## 本次实验的数据链理解

```text
ESP32-S3
    ↓
Wi-Fi
    ↓
手机热点局域网
    ↓
DHCP 分配本地网络参数
    ↓
有上游互联网？
    ├── 有 → TCP 到 example.com:80 成功
    └── 无 → 外部 TCP 连接失败
```

## 当前结论

**REAL TEST PASS：Wi-Fi Connected ≠ Internet Reachable**

已真实验证：

```text
有互联网：
Wi-Fi PASS
→ 获得本地 IP
→ External TCP PASS

无互联网：
Wi-Fi PASS
→ 仍获得本地 IP
→ External TCP FAIL
```

## 下一步

当前 Wi-Fi / 基础网络 Lab 已包括：

1. `wifi_scan`
2. `wifi_connect`
3. `wifi_reconnect`
4. `wifi_reachability`

下一步再继续更上层的网络通信验证时，可以开始进入：
- HTTP 基础请求，或
- MQTT Broker 连接 / Publish

具体先做哪个，以智哨项目后续真实通信架构为准。
