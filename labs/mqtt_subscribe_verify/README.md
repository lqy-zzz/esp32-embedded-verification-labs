# MQTT Subscribe Verify Lab

- 日期：2026-10-10
- 项目关联：智哨防灾 / NODE-01
- 平台：ESP32-S3 + PC Python
- Broker：`test.mosquitto.org:1883`
- Topic：`zhishao/node01/zzzlqy`
- 状态：REAL TEST PASS（ESP32 Publisher → Broker → PC Subscriber）
- ESP32 发布代码：沿用上一 Lab `mqtt_publish`
- PC Subscriber 代码：待本人放入 `PC-MQTT-SUBSCRIBER/mqtt_subscriber.py`

> 本 Lab 验证的是端到端 MQTT 消息接收：
> ESP32 发布消息后，经过 Broker 转发，PC 端独立 Subscriber 能否实际收到相同 Payload。

## 1. 我在测试什么？

我在测试：

1. ESP32-S3 通过 MQTT 向指定 Topic 发布消息；
2. PC 端作为另一个 MQTT Client，订阅相同 Topic；
3. 验证 PC 是否真的收到 ESP32 发布的 Payload。

测试链路：

```text
ESP32 Publisher
      ↓
MQTT Broker
      ↓
PC Subscriber
```

Topic：

`zhishao/node01/zzzlqy`

Payload：

`NODE-01 MQTT LAB TEST`

## 2. 为什么需要这个技术？

因为项目后续需要 ESP32 把数据发送到边缘 AI 层。

本次先用 PC 代替未来的昇腾侧接收端，验证：

- ESP32 可以作为 Publisher
- Broker 可以中转消息
- 另一个独立 Client 可以作为 Subscriber 实际收到消息

这为后续把 PC Subscriber 替换成昇腾开发板上的接收程序提供基础验证。

## 3. 我观察到了什么？

ESP32 端真实输出：

```text
[PASS] MQTT broker connected.
[3] Publishing topic: zhishao/node01/zzzlqy
[PASS] MQTT message published.
```

PC 端真实输出：

```text
Connected to MQTT Broker
Message received!
Topic: zhishao/node01/zzzlqy
Payload: NODE-01 MQTT LAB TEST
```

这说明：

- ESP32 成功连接 Broker
- ESP32 向目标 Topic 发布消息
- PC 订阅相同 Topic
- Broker 把消息转发给 PC Subscriber
- PC 实际拿到了与 ESP32 发布内容一致的 Payload

因此本 Lab 可以记录为：

**REAL TEST PASS：ESP32 Publisher → Broker → Independent PC Subscriber**

对应证据：

`evidence/mqtt_end_to_end.png`

## 4. 我踩了什么坑？

### 4.1 Python 还不熟，但当前只学项目需要的部分

目前还没有系统学习 Python。

这次只用到了最基础的几项：

- 变量赋值
- `print()`
- 函数定义 `def`
- 函数调用
- MQTT 回调函数
- `message.payload.decode()`

后续 AI / CV 学习会自然接触更多 Python，因此当前不需要为了这个 Lab 单独停下来系统学习整门 Python。

### 4.2 Publisher / Broker / Subscriber 的职责

#### Publisher

Publisher 负责把消息发布到指定 Topic。

本 Lab 中：

```text
ESP32-S3 = Publisher
```

#### Broker

Broker 是 MQTT 消息中转站。

它接收 Publisher 的消息，并根据 Topic 转发给对应 Subscriber。

#### Subscriber

Subscriber 订阅某个 Topic。

订阅后，只要 Broker 收到该 Topic 的新消息，就会把消息推送给 Subscriber。

这说明 MQTT 可以让发送端与接收端解耦：

```text
Publisher
    ↓
  Broker
    ↓
Subscriber
```

Publisher 不需要直接知道 Subscriber 的 IP 或业务实现。

### 4.3 Callback 是什么？

本次 PC 端使用：

```python
client.on_message = on_message
```

这里不是立即执行 `on_message()`。

它的意思是：

> 告诉 Paho MQTT：
> “以后只要收到 MQTT 消息，就自动调用这个函数。”

因此 Callback（回调函数）可以理解成：

**先把“事件发生时该做什么”登记给库，等事件真的发生后，由库反过来调用这个函数。**

本 Lab 中的过程：

```text
程序启动
    ↓
连接 Broker
    ↓
订阅 Topic
    ↓
持续等待
    ↓
Broker 推送消息
    ↓
Paho 自动调用 on_message()
    ↓
打印 Topic / Payload
```

这是一种事件驱动的处理方式。

### 4.4 为什么需要 `loop_forever()`？

订阅不是“读取一次消息”。

`client.subscribe(TOPIC)` 的意思更接近：

> “以后这个 Topic 有新消息，请转发给我。”

所以程序需要保持运行并持续处理网络事件。

`client.loop_forever()` 就承担这个工作。

如果程序订阅后立即退出，那么后续 Broker 推送来的消息就没有程序继续接收和处理。

### 4.5 为什么 PC 真正看到 Payload，比 ESP32 自己打印 Publish PASS 证据更强？

ESP32 端：

```text
[PASS] MQTT message published.
```

只是发送侧自己的日志。

它不能独立证明另一个客户端已经收到消息。

本次 PC 端独立打印：

```text
Payload: NODE-01 MQTT LAB TEST
```

说明消息已经真实经过：

```text
ESP32
↓
Broker
↓
另一个 MQTT Client
```

因此这是独立接收端证据，证明级别比发送端自报成功更高。

但仍然要区分：

```text
Subscriber 收到消息
≠
未来昇腾业务程序已经完成处理
```

后续真正接入昇腾后，还要继续验证业务处理层。

### 4.6 `No such file or directory` 是路径问题，不是 MQTT 问题

第一次运行：

```bash
py mqtt_subscriber.py
```

终端当前目录在：

```text
<LOCAL_PATH>
```

而文件实际放在 Desktop。

因此 Python 报：

```text
No such file or directory
```

执行：

```bash
cd Desktop
```

进入正确目录后，再运行：

```bash
py mqtt_subscriber.py
```

程序正常启动。

这个问题属于：

**文件路径 / 当前工作目录问题**

不是：

- MQTT Broker 错误
- Python 库错误
- ESP32 错误
- 网络错误

这次再次体现了分层 Debug：

```text
先判断错误属于哪一层
再修改对应部分
```

## 本次协议链理解

```text
Publisher
= 发布消息

Broker
= 中转消息

Topic
= 消息频道 / 路由

Subscriber
= 订阅 Topic 并接收消息

Callback
= 事件发生时由库自动调用的处理函数
```

## 本次完整消息流

```text
ESP32
  │
  │ Publish
  ▼
Topic: zhishao/node01/zzzlqy
  │
  ▼
MQTT Broker
  │
  │ 转发
  ▼
PC Subscriber
  │
  ▼
on_message()
  │
  ▼
Payload:
NODE-01 MQTT LAB TEST
```

## 当前结论

**REAL TEST PASS：端到端 MQTT 消息接收已在 ESP32 → 公共 Broker → PC Subscriber 路径上验证通过。**

当前仍未验证：

- ESP32 → 昇腾开发板端到端链路
- QoS 1 / QoS 2
- Broker / Subscriber 断线后的恢复
- TLS
- 正式消息格式
- 昇腾端业务程序是否成功处理消息

## 下一步

下一阶段可以开始把“PC Subscriber”逐步替换为项目真实接收端，或者先继续做 MQTT 可靠性验证。

优先级应根据智哨当前集成进度决定，不为了学习 MQTT 而无限扩展实验。
