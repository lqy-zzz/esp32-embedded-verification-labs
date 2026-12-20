#include <WiFi.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "WRONG_PASSWORD";

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 Wi-Fi Connect Test ===");

  // TODO 1:
  // 设置为 WIFI_STA 模式
  WiFi.mode(WIFI_STA);

  Serial.print("[1] Connecting to: ");
  Serial.println(ssid);

  // TODO 2:
  // 使用 WiFi.begin() 发起连接
  WiFi.begin(ssid,password);

  // 记录开始连接的时间
  unsigned long startTime = millis();

  // TODO 3:
  // 当：
  // 1. WiFi 还没有连接成功
  // 并且
  // 2. 当前时间 - startTime < 15000 ms
  //
  // 就继续等待
  //
  // 每隔 500 ms 输出一个 "."
  while(WiFi.status()!=WL_CONNECTED&&(millis()-startTime)<15000){
    Serial.print(".");
    delay(500);
  }

  Serial.println();

  // TODO 4:
  // 再次检查 WiFi.status()
  //
  // 如果已经 WL_CONNECTED：
  //   输出 [PASS]
  //   输出 WiFi.localIP()
  //   输出 WiFi.RSSI()
  //
  // 否则：
  //   输出 [FAIL] Wi-Fi connection timeout.
  if(WiFi.status()==WL_CONNECTED){
    Serial.println("[PASS]");
    Serial.println(WiFi.localIP());
    Serial.println(WiFi.RSSI());
  }else{
    Serial.println("Wi-Fi connection timeout");
  }

  Serial.println("=== TEST FINISHED ===");
}

void loop() {

}