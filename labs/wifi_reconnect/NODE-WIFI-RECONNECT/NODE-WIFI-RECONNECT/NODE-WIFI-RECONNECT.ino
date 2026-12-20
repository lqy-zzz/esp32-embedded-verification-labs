#include<WiFi.h>
const char* ssid="YOUR_WIFI_SSID";
const char* password="YOUR_WIFI_PASSWORD";
unsigned long lastReconnectTime=0;
bool wasConnected=false;
void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  Serial.println("=== NODE-01 Wi-Fi Reconnect Test ===");
  Serial.println("[INIT] Connecting...");
  WiFi.begin(ssid,password);
  unsigned long starttime=millis();
  while(WiFi.status()!=WL_CONNECTED&&(millis()-starttime)<=15000){
    Serial.print(".");
    delay(500);
  }
   Serial.println();
   if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[CONNECTED] Initial Wi-Fi connection established.");
    wasConnected = true;
  } else {
    Serial.println("[INIT FAIL] Initial connection failed.");
    wasConnected = false;
  }
}

void loop() {

  if (WiFi.status() == WL_CONNECTED) {

    // 如果上一次是断开的
    // 说明刚刚发生了“重新连接成功”
    if (!wasConnected) {
      Serial.println("[RECONNECTED] Wi-Fi connected again.");

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
    }

    // TODO：
    // 更新 wasConnected
    wasConnected=true;

  } else {

    // 如果上一次还是连接的
    // 说明刚刚发生了“断线”
    if (wasConnected) {
      Serial.println("[DISCONNECTED]");
    }

    // TODO：
    // 更新 wasConnected
    wasConnected=false;

    // 每隔 5 秒允许尝试一次
    if (millis() - lastReconnectTime >= 10000) {
      Serial.println("[RETRY] Trying Wi-Fi again...");
      // TODO：
      // 重新发起连接
      WiFi.begin(ssid, password);
      // TODO：
      // 记录“本次重连尝试”的时间
      lastReconnectTime=millis();
    }
  }
}