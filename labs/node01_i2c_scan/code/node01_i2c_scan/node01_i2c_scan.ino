#include <Wire.h>

#define I2C_SDA 8
#define I2C_SCL 9

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 Full I2C Bus Scanner ===");

  // Initialize the I2C bus on NODE-01's verified pins.
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("[1] Scanning I2C bus...");

  uint8_t deviceCount = 0;

  // Scan the common usable 7-bit I2C address range.
  for (uint8_t address = 0x08; address <= 0x77; address++) {
    Wire.beginTransmission(address);
    uint8_t error = Wire.endTransmission();

    // ACK: a device responded at this address.
    if (error == 0) {
      Serial.print("[FOUND] I2C device at 0x");
      if (address < 0x10) {
        Serial.print("0");
      }
      Serial.print(address, HEX);

      // These names are from the known wiring/address plan;
      // an I2C scan alone does not independently identify the chip.
      if (address == 0x48) {
        Serial.print("  -> ADS1115");
      } else if (address == 0x68) {
        Serial.print("  -> IMU_TOP");
      } else if (address == 0x69) {
        Serial.print("  -> IMU_TOE");
      }

      Serial.println();
      deviceCount++;
    }
  }

  Serial.println();
  Serial.print("[2] Devices found = ");
  Serial.println(deviceCount);

  if (deviceCount == 3) {
    Serial.println("[INFO] Expected NODE-01 device count reached.");
  } else {
    Serial.println("[INFO] Device count differs from expected 3.");
  }
  Serial.println("=== TEST FINISHED ===");
}

void loop() {
  // One-shot scan, as in the actual test.
}
