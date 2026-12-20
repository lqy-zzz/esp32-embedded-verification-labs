# Evidence

## connect_success.png

真实正向连接测试截图。

观察到：
- 程序进入 `[PASS]`
- 本地 IP：`192.168.1.102`
- RSSI：`-48`
- 程序运行到 `=== TEST FINISHED ===`

## connect_timeout.png

真实错误密码 / 连接失败测试截图。

观察到：
- 程序持续等待并打印 `.`
- 最终输出 `Wi-Fi connection timeout.`
- 程序运行到 `=== TEST FINISHED ===`

这份证据验证的是“连接失败后能通过超时退出”，不是断网重连测试。
