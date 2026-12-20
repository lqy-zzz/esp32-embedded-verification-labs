
#include <Wire.h>

#define I2C_SDA 8
#define I2C_SCL 9

#define ICM_ADDR       0x69
#define WHO_AM_I_REG   0x75
#define EXPECTED_ID    0x47

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 ICM-42688-P WHO_AM_I Test ===");

  Wire.begin(I2C_SDA, I2C_SCL);

  // 1. 选择 ICM 的 WHO_AM_I 寄存器
  Wire.beginTransmission(ICM_ADDR);

  Wire.write(WHO_AM_I_REG);

  uint8_t error = Wire.endTransmission(false);

  if (error != 0) {
    Serial.print("[FAIL] Register address write failed. Error = ");
    Serial.println(error);
    return;
  }

  // 2. 请求读取 1 byte
  uint8_t count = Wire.requestFrom(ICM_ADDR, (uint8_t)1);

  if (count != 1) {
    Serial.println("[FAIL] Failed to read WHO_AM_I.");
    return;
  }

  // 3. 从接收缓冲区取出数据
  uint8_t whoAmI = Wire.read();

  Serial.print("WHO_AM_I = 0x");

  if (whoAmI < 0x10) {
    Serial.print("0");
  }

  Serial.println(whoAmI, HEX);

  // 4. 检查芯片 ID
  if (whoAmI == EXPECTED_ID) {
    Serial.println("[PASS] ICM-42688-P identity confirmed.");
  } else {
    Serial.println("[FAIL] Unexpected WHO_AM_I value.");
  }

  Serial.println("=== TEST FINISHED ===");
}

void loop() {
}
