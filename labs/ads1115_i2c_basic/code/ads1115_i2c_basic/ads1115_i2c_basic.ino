// ADS1115 I2C address ACK check (reproduction example; NOT yet run by user).
// Verified historical observation: NODE-01 full I2C scanner found 0x48.
// This standalone sketch was written during lab archiving.
// ACK does not verify ADC conversion or measurement accuracy.

#include <Arduino.h>
#include <Wire.h>

constexpr uint8_t I2C_SDA_PIN = 8;
constexpr uint8_t I2C_SCL_PIN = 9;
constexpr uint8_t ADS1115_I2C_ADDR = 0x48;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== ADS1115 I2C ACK CHECK (REPRODUCTION) ===");

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(100000);

  // Address-only transaction: check whether something sends an I2C ACK.
  Wire.beginTransmission(ADS1115_I2C_ADDR);
  uint8_t error = Wire.endTransmission();

  if (error == 0) {
    Serial.println("[ACK] 0x48 responded on the I2C bus.");
    Serial.println("[INFO] Address expected to be ADS1115 per NODE-01 wiring.");
    Serial.println("[INFO] ADC conversion/function NOT verified by this sketch.");
  } else {
    Serial.print("[NO ACK] Address 0x48 did not respond, I2C error = ");
    Serial.println(error);
  }

  Serial.println("=== TEST FINISHED ===");
}

void loop() {
  // One-time ACK check only.
}
