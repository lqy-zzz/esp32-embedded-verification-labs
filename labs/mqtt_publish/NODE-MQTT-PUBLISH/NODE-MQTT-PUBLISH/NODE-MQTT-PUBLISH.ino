#include <WiFi.h>
#include <ArduinoMqttClient.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* broker = "test.mosquitto.org";
const int port = 1883;

// 公共 Broker 上 Topic 最好尽量独特
const char* topic = "zhishao/node01/zzzlqy";

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 MQTT Publish Test ===");

  // =========================
  // 1. Wi-Fi
  // =========================

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long startTime = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startTime < 15000
  ) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();

  // TODO 1
  // 如果 Wi-Fi 没连接成功：
  // 打印 [FAIL] Wi-Fi not connected.
  // return
  if(WiFi.status()!=WL_CONNECTED){
    Serial.println("[FAIL] Wi-Fi not connected.");
    return;
  }

  Serial.println("[PASS] Wi-Fi connected.");

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());


  // =========================
  // 2. MQTT Broker
  // =========================

  Serial.print("[2] Connecting MQTT broker: ");
  Serial.print(broker);
  Serial.print(":");
  Serial.println(port);


  // TODO 2
  //
  // 调用：
  // mqttClient.connect(broker, port)
  //
  // 保存返回结果到 bool 变量
  //
  // 如果失败：
  // 打印 [FAIL] MQTT broker connection failed.
  //
  // 再打印：
  // mqttClient.connectError()
  //
  // 然后 return
  bool mqttconnect=mqttClient.connect(broker,port);
  if(!mqttconnect){
    Serial.println("[FAIL] MQTT broker connection failed.");
    Serial.println( mqttClient.connectError());
    return;
  }

  Serial.println("[PASS] MQTT broker connected.");


  // =========================
  // 3. Publish
  // =========================

  Serial.print("[3] Publishing topic: ");
  Serial.println(topic);

  // TODO 3
  //
  // 开始一条 MQTT 消息：
  //
  // mqttClient.beginMessage(topic);
  //
  // 写入：
  //
  // "NODE-01 MQTT LAB TEST"
  //
  // 然后：
  //
  // mqttClient.endMessage();
  mqttClient.beginMessage(topic);
  mqttClient.print("NODE-01 MQTT LAB TEST");
  mqttClient.endMessage();

  Serial.println("[PASS] MQTT message published.");

  Serial.println("=== TEST FINISHED ===");
}

void loop() {

}