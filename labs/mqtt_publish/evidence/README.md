# Evidence

## mqtt_publish_test.png

真实 MQTT Publish 测试截图。

可以观察到：

- Wi-Fi 连接成功
- IP：`192.168.192.192`
- MQTT Broker：`test.mosquitto.org:1883`
- Broker 连接成功
- 发布 Topic：`zhishao/node01/zzzlqy`
- 程序输出 `[PASS] MQTT message published.`
- 程序执行到 `=== TEST FINISHED ===`

本截图只能证明发送侧流程已经执行完成，不能独立证明另一个 Subscriber 已收到消息。

## serial_log.txt

从真实截图中转录的关键串口日志，方便文本检索和后续复盘。
