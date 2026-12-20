# Evidence

## mqtt_end_to_end.png

真实实验截图，左侧为 ESP32 串口，右侧为 PC Python Subscriber。

ESP32 侧：

```text
[PASS] MQTT broker connected.
[3] Publishing topic: zhishao/node01/zzzlqy
[PASS] MQTT message published.
```

PC 侧：

```text
Connected to MQTT Broker
Message received!
Topic: zhishao/node01/zzzlqy
Payload: NODE-01 MQTT LAB TEST
```

该证据证明：

ESP32 发布的 MQTT 消息经过 Broker 后，被另一个独立 MQTT Client 实际接收。

截图中还记录了一次：

`No such file or directory`

其原因是终端当前工作目录与 Python 文件所在目录不一致；切换到 Desktop 后问题解决。
