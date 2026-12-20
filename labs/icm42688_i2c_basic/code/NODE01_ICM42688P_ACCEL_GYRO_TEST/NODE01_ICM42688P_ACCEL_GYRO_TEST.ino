#include <Wire.h>

#define I2C_SDA 8
#define I2C_SCL 9

#define ICM_ADDR        0x68

#define PWR_MGMT0       0x4E
#define ACCEL_DATA_X1   0x1F
const float ACCEL_SCALE=2048.0f;
const float GYRO_SCALE=16.4f;

// --------------------------------------------------
// 向 ICM 的某个寄存器写入 1 byte
// --------------------------------------------------
bool writeRegister(uint8_t reg, uint8_t value) {

  Wire.beginTransmission(ICM_ADDR);

  // 先告诉 ICM：要操作哪个寄存器
  Wire.write(reg);

  // 再写入这个寄存器的新值
  Wire.write(value);

  uint8_t error = Wire.endTransmission();

  return error == 0;
}


// --------------------------------------------------
// 从某个起始寄存器开始，连续读取多个 byte
// --------------------------------------------------
bool readRegisters(
  uint8_t startReg,
  uint8_t* buffer,
  uint8_t length
) {

  Wire.beginTransmission(ICM_ADDR);

  // 告诉 ICM：从哪个寄存器开始读
  Wire.write(startReg);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  uint8_t count = Wire.requestFrom(
    ICM_ADDR,
    length
  );

  if (count != length) {
    return false;
  }

  for (uint8_t i = 0; i < length; i++) {
    buffer[i] = Wire.read();
  }

  return true;
}


void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println(
    "=== NODE-01 ICM-42688-P Acc/Gyro Raw Test ==="
  );

  Wire.begin(I2C_SDA, I2C_SCL);


  // ==================================================
  // 1. 开启 Accel + Gyro
  //
  // PWR_MGMT0 = 0x0F
  //
  // bit3:2 = 11 → Gyro Low Noise
  // bit1:0 = 11 → Accel Low Noise
  // ==================================================

  Serial.println("[1] Enabling accelerometer and gyroscope...");

  if (!writeRegister(PWR_MGMT0, 0x0F)) {

    Serial.println("[FAIL] Failed to configure PWR_MGMT0.");

    return;
  }

  // 给陀螺仪启动时间
  delay(50);

  Serial.println("[PASS] Accel/Gyro enabled.");
}


void loop() {

  // 六轴：
  //
  // Accel X = 2 byte
  // Accel Y = 2 byte
  // Accel Z = 2 byte
  //
  // Gyro X  = 2 byte
  // Gyro Y  = 2 byte
  // Gyro Z  = 2 byte
  //
  // 总共 = 12 byte

  uint8_t data[12];


  if (!readRegisters(
        ACCEL_DATA_X1,
        data,
        12
      )) {

    Serial.println("[FAIL] Sensor data read failed.");

    delay(500);

    return;
  }


  // ==================================================
  // 2. 两个 8-bit 拼成一个 16-bit 有符号数
  // ==================================================

  int16_t accelX =
    (int16_t)((data[0] << 8) | data[1]);

  int16_t accelY =
    (int16_t)((data[2] << 8) | data[3]);

  int16_t accelZ =
    (int16_t)((data[4] << 8) | data[5]);


  int16_t gyroX =
    (int16_t)((data[6] << 8) | data[7]);

  int16_t gyroY =
    (int16_t)((data[8] << 8) | data[9]);

  int16_t gyroZ =
    (int16_t)((data[10] << 8) | data[11]);


  // ==================================================
  // 3. 打印原始值
  // ==================================================

  Serial.print("ACC ");

  Serial.print("X=");
  Serial.print(accelX);

  Serial.print(" Y=");
  Serial.print(accelY);

  Serial.print(" Z=");
  Serial.print(accelZ);


  Serial.print(" | GYRO ");

  Serial.print("X=");
  Serial.print(gyroX);

  Serial.print(" Y=");
  Serial.print(gyroY);

  Serial.print(" Z=");
  Serial.println(gyroZ);
  //4.打印计算值
  float accelX_g=accelX/ACCEL_SCALE;
  float accelY_g=accelY/ACCEL_SCALE;
  float accelZ_g=accelZ/ACCEL_SCALE;
  float gyroX_dps=gyroX/GYRO_SCALE;
  float gyroY_dps=gyroY/GYRO_SCALE;
  float gyroZ_dps=gyroZ/GYRO_SCALE;

  // 4. 打印换算后的物理量

Serial.print("ACC[g] X=");
Serial.print(accelX_g, 3);

Serial.print(" Y=");
Serial.print(accelY_g, 3);

Serial.print(" Z=");
Serial.println(accelZ_g, 3);


Serial.print("GYRO[dps] X=");
Serial.print(gyroX_dps, 3);

Serial.print(" Y=");
Serial.print(gyroY_dps, 3);

Serial.print(" Z=");
Serial.println(gyroZ_dps, 3);

Serial.println("--------------------");

delay(200);
  delay(200);
}