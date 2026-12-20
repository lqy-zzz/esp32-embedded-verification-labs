#include <WiFi.h> 

#include <string.h>
void setup() {
  Serial.begin(115200);
  delay(1000);
bool targetFound = false;
  Serial.println();
  Serial.println("=== NODE-01 Wi-Fi Scan Test ===");

  // 1. 启用 STA 模式，也就是 Wi-Fi 客户端模式
  if (!WiFi.mode(WIFI_STA)) {
    Serial.println("[FAIL] Failed to enable Wi-Fi STA mode.");
    return;
  }

  // 2. 断开可能存在的连接
  // 不关闭 Wi-Fi，也不删除已保存的网络配置
  WiFi.disconnect(false, false);
  delay(100);

  Serial.println("[1] Wi-Fi STA mode enabled.");
  Serial.println("[2] Scanning nearby networks...");

  // 3. 同步扫描：等待扫描完成，再返回结果
  int networkCount = WiFi.scanNetworks();

  if (networkCount < 0) {
    Serial.print("[FAIL] Scan error. Code = ");
    Serial.println(networkCount);

    WiFi.scanDelete();
    return;
  }

  Serial.print("[3] Networks found = ");
  Serial.println(networkCount);

  if (networkCount == 0) {
    Serial.println("[INFO] Scan completed, but no networks were found.");
    Serial.println("[INFO] Check a nearby 2.4 GHz access point.");
  } else {
    //找到目标网络
   
    const char scan_wifi1[]="YOUR_TARGET_SSID";
    // 4. 逐个打印扫描到的网络
    for (int i = 0; i < networkCount; i++) {
      Serial.print(i + 1);
      String scan_wifi2=WiFi.SSID(i);//String声明与char数组不同
      if(strcmp(scan_wifi1,scan_wifi2.c_str())==0){
        Serial.print("目标网络找到！");
        targetFound = true;
      }
      Serial.print(" | SSID: ");
      Serial.print(WiFi.SSID(i));

      Serial.print(" | RSSI: ");
      Serial.print(WiFi.RSSI(i));
      Serial.print(" dBm");

      Serial.print(" | Channel: ");
      Serial.println(WiFi.channel(i));
    }

    Serial.println("[PASS] Wi-Fi scan detected nearby networks.");
    Serial.println("[INFO] Network connection has NOT been tested.");
  }
  if(!targetFound){
    Serial.println("目标网络没有找到！");
  }
  
  // 5. 释放本次扫描结果占用的内存
  WiFi.scanDelete();

  Serial.println("=== TEST FINISHED ===");
}

void loop() {
  // 只在启动时扫描一次
}