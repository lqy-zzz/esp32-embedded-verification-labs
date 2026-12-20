# ESP32-S3 MQTT Publish Lab

- 日期：2026-10-10
- 项目关联：智哨防灾 / NODE-01
- 平台：ESP32-S3 + Arduino
- MQTT Broker：`test.mosquitto.org:1883`
- Topic：`zhishao/node01/zzzlqy`
- 状态：REAL TEST PASS（仅限 ESP32 → Broker 连接 + Publish 执行）
- 代码：待本人放入 `NODE-MQTT-PUBLISH/NODE-MQTT-PUBLISH.ino`

> 本 Lab 只验证：ESP32-S3 在具备 Wi-Fi / IP / TCP 网络能力后，能否使用 MQTT 协议连接 Broker，并向指定 Topic 发布一条测试消息。
> 本 Lab 暂未验证另一端 Subscriber 是否真正收到消息，因此不能写成“端到端 MQTT 通信已通过”。

## 1. 我在测试什么？

我在测试 ESP32-S3 通过 TCP 具备外部网络通信能力后，能不能继续通过 MQTT 协议连接 MQTT Broker，并向指定 Topic 发布一条消息。

测试链路：

```text
ESP32-S3
    ↓
Wi-Fi
    ↓
IP
    ↓
TCP
    ↓
MQTT
    ↓
Broker
```

发布 Topic：

`zhishao/node01/zzzlqy`

测试 Payload：

`NODE-01 MQTT LAB TEST`

## 2. 为什么需要这个技术？

因为 NODE-01 后续需要把采集到的数据传到华为昇腾开发板所在的边缘 AI 层。

MQTT 可以作为设备与后端 / 边缘计算节点之间的一种消息传输方式：

```text
NODE-01（Publisher）
        ↓
     MQTT Broker
        ↓
昇腾侧客户端（Subscriber）
```

ESP32 可以把数据发布到 Topic；另一端订阅对应 Topic 后再接收数据。

## 3. 我观察到了什么？

真实串口日志中观察到：

- Wi-Fi 连接成功
- ESP32 获得本地 IP：`192.168.192.192`
- 成功连接 MQTT Broker：`test.mosquitto.org:1883`
- 程序执行了对 Topic `zhishao/node01/zzzlqy` 的 Publish
- 程序运行到 `=== TEST FINISHED ===`

关键日志：

```text
[PASS] Wi-Fi connected.
IP: 192.168.192.192
[2] Connecting MQTT broker: test.mosquitto.org:1883
[PASS] MQTT broker connected.
[3] Publishing topic: zhishao/node01/zzzlqy
[PASS] MQTT message published.
=== TEST FINISHED ===
```

对应证据：

- `evidence/mqtt_publish_test.png`
- `evidence/serial_log.txt`

### 当前能下的结论

本次已经真实验证：

- ESP32-S3 可以在当前网络环境中连接 MQTT Broker
- MQTT 客户端能够建立 MQTT 连接
- 程序能够执行一次向指定 Topic 的 Publish

当前还没有验证：

- Broker 是否按更高 QoS 对消息完成确认
- 是否有另一个 Subscriber 实际收到该消息
- 昇腾开发板是否收到该消息
- QoS 1 / QoS 2
- TLS / 8883
- 断线后的 MQTT 重连
- Publish 失败重试
- 长时间稳定性
- 正式 Topic 设计与消息格式

所以本 Lab 的结论是：

**REAL TEST PASS：ESP32 → MQTT Broker Connect + Publish**

不能写成：

**端到端 MQTT 消息传输已经验证。**

## 4. 我踩了什么坑？

### 4.1 `WiFiClient` 和 `MqttClient` 的关系

`WiFiClient` 提供底层 TCP 网络连接能力。

`MqttClient` 在这个 TCP 连接能力之上实现 MQTT 协议。

代码：

```cpp
WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);
```

可以理解为：

> 创建一个 MQTT 客户端，并让它使用 `wifiClient` 作为底层网络传输工具。

对应协议关系：

```text
MQTT
 ↓
TCP
 ↓
IP
 ↓
Wi-Fi
```

### 4.2 Broker 是什么？

Broker 可以理解成 MQTT 的消息中转站：

```text
Publisher
    ↓
  Broker
    ↓
Subscriber
```

Broker 根据 Topic 把消息转发给订阅者。

### 4.3 Topic 是什么？

Topic 可以理解成 MQTT 中的消息频道 / 路由名称。

本次使用：

`zhishao/node01/zzzlqy`

以后正式项目可以再设计 telemetry / status / alarm 等 Topic，本 Lab 不冻结正式结构。

### 4.4 为什么“程序执行了 Publish”不等于“另一端已经收到”？

当前程序证明的是：

```text
ESP32 执行 Publish
```

但是没有另一个 Subscriber 作为接收证据。

因此：

```text
执行 Publish
≠
Broker 一定已经按我们期望确认消息
≠
Subscriber 一定已经收到
≠
最终业务程序已经成功处理
```

下一步需要增加另一个 MQTT Client 订阅同一个 Topic，实际看到：

`NODE-01 MQTT LAB TEST`

才能继续验证端到端消息接收。

### 4.5 有实际动作的函数尽量不要为了判断重复调用

如果一个函数会产生实际动作，例如建立连接、发消息，尽量调用一次并保存结果，再判断。

本次 MQTT Broker 连接继续使用：

```cpp
bool mqttconnect = mqttClient.connect(broker, port);
```

再根据 `mqttconnect` 做成功 / 失败判断。

## 本次协议链理解

```text
Wi-Fi     = 接入无线网络
IP        = 网络寻址
TCP       = 建立可靠传输连接
MQTT      = 建立在 TCP 之上的消息协议
Broker    = MQTT 消息中转站
Topic     = 消息频道 / 路由名称
Publish   = 向某个 Topic 发布消息
Subscribe = 订阅某个 Topic 并接收消息
```

## 当前学习原则

具体 API 不要求全部背下来。

当前更重要的是：

- 能读懂代码
- 知道各层协议和对象的大致职责
- 能根据需求自己写出模块骨架
- 具体函数名和参数忘记时会查文档
- 碰到会阻碍项目推进的问题再深入学习

## 下一步

下一 Lab 建议做：

`mqtt_subscribe_verify`

目标：

```text
ESP32 Publish
      ↓
MQTT Broker
      ↓
另一个 Client Subscribe
      ↓
实际收到：
NODE-01 MQTT LAB TEST
```

这样才能第一次验证：

**消息确实从 ESP32 经过 Broker 到达另一个 MQTT 客户端。**
