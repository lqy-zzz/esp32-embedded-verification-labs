#include <WiFi.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* host = "example.com";
const uint16_t port = 80;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 Network Reachability Test ===");

  WiFi.mode(WIFI_STA);

  Serial.println("[1] Connecting Wi-Fi...");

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
  // 如果 Wi-Fi 没连成功：
  // 输出 [FAIL] Wi-Fi not connected.
  // 然后 return
if(WiFi.status()!=WL_CONNECTED){
  Serial.println("[FAIL] Wi-Fi not connected.");
  return;
}

  Serial.println("[PASS] Wi-Fi connected.");

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());


  // 创建一个 TCP Client
  WiFiClient client;


  Serial.print("[2] Connecting to ");
  Serial.print(host);
  Serial.print(":");
  Serial.println(port);


  // TODO 2
  //
  // 调用 client.connect(host, port)
  //
  // 如果成功：
  // 输出 [PASS] External server reachable.
  //
  // 如果失败：
  // 输出 [FAIL] External server unreachable.
  bool connected = client.connect(host, port);

if(connected){
  Serial.println("[PASS] External server reachable.");
  client.stop();
}else{
  Serial.println("[FAIL] External server unreachable.");
}

  // TODO 3
  // 如果已经连接成功：
  // 使用 client.stop()
  // 主动关闭这次 TCP 连接

  Serial.println("=== TEST FINISHED ===");
}

void loop() {

}