
#include <Wire.h>

#define I2C_SDA 8
#define I2C_SCL 9

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 ICM-42688-P I2C Scanner ===");

  Wire.begin(I2C_SDA, I2C_SCL);

  Serial.println("[1] Scanning I2C bus...");

  int deviceCount = 0;

  for (uint8_t address = 0x08; address <= 0x77; address++) {

    Wire.beginTransmission(address);

    uint8_t error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("[FOUND] I2C device at 0x");

      if (address < 0x10) {
        Serial.print("0");
      }

      Serial.println(address, HEX);

      deviceCount++;
    }
  }

  Serial.print("[2] Devices found = ");
  Serial.println(deviceCount);

  if (deviceCount == 0) {
    Serial.println("[FAIL] No I2C devices found.");
  }

  Serial.println("=== TEST FINISHED ===");
}

void loop() {
}
