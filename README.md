# ESP32-S3 Embedded Verification Labs

[![Platform](https://img.shields.io/badge/Platform-ESP32--S3-E7352C?style=flat-square&logo=espressif&logoColor=white)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/Framework-Arduino%20%2F%20Python-00979D?style=flat-square)](https://www.arduino.cc/)
[![License: MIT](https://img.shields.io/badge/License-MIT-green?style=flat-square)](./LICENSE)

Evidence-backed, single-responsibility hardware bring-up and IoT communication verification labs for **ESP32-S3**.  
*面向 **ESP32-S3** 的 12 个模块化硬件 Bring-up 与 IoT 通信实测验证实验。每个模块严格按“**源代码 + 实测证据 + 边界说明文档**”归档，不把“编译通过”混同为“实板验证通过”。*

---

## Engineering Methodology / 验证规范

Each lab directory follows a uniform three-part layout:

```text
labs/<module_name>/
├── code/ (or sketch/PC client dir)   # Minimal reproducible test code
├── evidence/                         # Serial logs, CSV excerpts, or screenshots from real hardware runs
└── README.md                         # Objective, setup, pass criteria, and explicit scope boundaries
```

- **Minimal variable isolation**: One module tests one capability (e.g., bus ACK, raw readout, continuous logging, reconnection, broker pub/sub).
- **Evidence first**: Results are tied to preserved serial excerpts, CSV logs, or hardware screenshots — never reconstructed or extrapolated beyond what was tested.
- **Credentials sanitized**: All personal Wi-Fi SSIDs/passwords and nearby AP identifiers have been replaced with placeholders (`YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`, `YOUR_TARGET_SSID`, etc.) before publication.

---

## 12-Lab Verification Matrix / 实验索引

### 1. I2C Bus & Sensors

| Lab | Scope | Key Devices / Addresses |
| :--- | :--- | :--- |
| [node01_i2c_scan](./labs/node01_i2c_scan/README.md) | I2C bus discovery & ACK scan | ESP32-S3 I2C bus |
| [ads1115_i2c_basic](./labs/ads1115_i2c_basic/README.md) | External 16-bit ADC communication & single-ended readout | ADS1115 (`0x48`) |
| [icm42688_i2c_basic](./labs/icm42688_i2c_basic/README.md) | IMU identification (`WHO_AM_I = 0x47`), 6-axis raw readout & motion plots | ICM-42688-P (`0x68` / `0x69`) |

### 2. SPI Storage & Combined Logging

| Lab | Scope | Key Notes |
| :--- | :--- | :--- |
| [sd_spi_basic](./labs/sd_spi_basic/README.md) | MicroSD SPI mount, write, and readback verification | Basic file I/O sanity check |
| [sd_continuous_log](./labs/sd_continuous_log/README.md) | Sustained sequential file logging verification | Continuous append log evidence |
| [dual_imu_sd_log](./labs/dual_imu_sd_log/README.md) | Dual ICM-42688-P simultaneous acquisition + MicroSD CSV logging | Includes accel/gyro plots & metadata |

### 3. Wi-Fi Connectivity & Resilience

| Lab | Scope | Key Notes |
| :--- | :--- | :--- |
| [wifi_scan](./labs/wifi_scan/README.md) | STA mode scan & target SSID matching | Target found / not-found evidence |
| [wifi_connect](./labs/wifi_connect/README.md) | STA Wi-Fi connection, IP acquisition & negative password test | Validates connect failure path |
| [wifi_reconnect](./labs/wifi_reconnect/README.md) | Link-drop detection and automatic reconnection | Real recovery log evidence |
| [wifi_reachability](./labs/wifi_reachability/README.md) | External TCP/IP reachability after DHCP lease | Distinguishes LAN IP vs WAN reachability |

### 4. MQTT End-to-End Telemetry

| Lab | Scope | Key Notes |
| :--- | :--- | :--- |
| [mqtt_publish](./labs/mqtt_publish/README.md) | ESP32-S3 → public broker (`test.mosquitto.org:1883`) connection & publish | Serial publish log evidence |
| [mqtt_subscribe_verify](./labs/mqtt_subscribe_verify/README.md) | End-to-end ESP32 Publisher → Broker → PC Python Subscriber verification | Independent Python client included |

---

## Quick Start / 快速使用

1. Open the desired `.ino` sketch inside `labs/<module>/` with Arduino IDE (ESP32 board package installed).
2. For Wi-Fi / MQTT labs, replace the placeholder credentials before flashing:
   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```
3. For `mqtt_subscribe_verify`, install `paho-mqtt` and run the PC subscriber first:
   ```bash
   pip install paho-mqtt
   python labs/mqtt_subscribe_verify/PC-MQTT-SUBSCRIBER/mqtt_subscriber.py
   ```
4. Open Serial Monitor at `115200` baud and compare output against the corresponding `evidence/` files.

---

## License

Released under the [MIT License](./LICENSE).