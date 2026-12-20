#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>

// ==================================================
// NODE-01 dual ICM-42688-P + MicroSD logging lab
// 目标：每 200 ms 记录一次双 IMU 六轴数据，累计 600 行。
// 注：根据本次对话中测试用草稿整理；并非从已烧录固件读取的原稿。
// ==================================================

#define I2C_SDA 8
#define I2C_SCL 9

#define IMU_TOP_ADDR 0x68
#define IMU_TOE_ADDR 0x69

#define SD_CS 10
#define SD_MOSI 11
#define SD_SCK 12
#define SD_MISO 13

#define WHO_AM_I 0x75
#define PWR_MGMT0 0x4E
#define ACCEL_DATA_X1 0x1F

// 本轮沿用此前基础实验所假定的量程灵敏度；尚未独立校验量程寄存器。
const float ACCEL_SCALE = 2048.0f;  // LSB/g
const float GYRO_SCALE = 16.4f;     // LSB/(degree/s)
const float GRAVITY = 9.80665f;     // m/s^2

const char* FILE_PATH = "/dual_imu_test.csv";
const uint32_t SAMPLE_INTERVAL_MS = 200;
const uint32_t TARGET_ROWS = 600;
const uint32_t SD_SPI_FREQUENCY = 1000000;

struct ImuData {
  float ax, ay, az;   // m/s^2
  float gx, gy, gz;   // degree/s
};

bool writeRegister(uint8_t address, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readRegisters(uint8_t address, uint8_t startReg,
                   uint8_t* buffer, uint8_t length) {
  Wire.beginTransmission(address);
  Wire.write(startReg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  uint8_t received = Wire.requestFrom(address, length);
  if (received != length) {
    return false;
  }
  for (uint8_t i = 0; i < length; i++) {
    buffer[i] = Wire.read();
  }
  return true;
}

bool initImu(uint8_t address) {
  uint8_t id = 0;
  if (!readRegisters(address, WHO_AM_I, &id, 1)) {
    return false;
  }
  if (id != 0x47) {
    return false;
  }
  if (!writeRegister(address, PWR_MGMT0, 0x0F)) {
    return false;
  }
  delay(50);
  return true;
}

bool readImu(uint8_t address, ImuData& data) {
  uint8_t buffer[12];
  if (!readRegisters(address, ACCEL_DATA_X1, buffer, 12)) {
    return false;
  }

  int16_t rawAx = (int16_t)((buffer[0] << 8) | buffer[1]);
  int16_t rawAy = (int16_t)((buffer[2] << 8) | buffer[3]);
  int16_t rawAz = (int16_t)((buffer[4] << 8) | buffer[5]);
  int16_t rawGx = (int16_t)((buffer[6] << 8) | buffer[7]);
  int16_t rawGy = (int16_t)((buffer[8] << 8) | buffer[9]);
  int16_t rawGz = (int16_t)((buffer[10] << 8) | buffer[11]);

  data.ax = (rawAx / ACCEL_SCALE) * GRAVITY;
  data.ay = (rawAy / ACCEL_SCALE) * GRAVITY;
  data.az = (rawAz / ACCEL_SCALE) * GRAVITY;
  data.gx = rawGx / GYRO_SCALE;
  data.gy = rawGy / GYRO_SCALE;
  data.gz = rawGz / GYRO_SCALE;
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== NODE-01 DUAL IMU + SD TEST ===");

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  if (!initImu(IMU_TOP_ADDR)) {
    Serial.println("[FAIL] IMU_TOP init failed.");
    return;
  }
  Serial.println("[PASS] IMU_TOP initialized.");

  if (!initImu(IMU_TOE_ADDR)) {
    Serial.println("[FAIL] IMU_TOE init failed.");
    return;
  }
  Serial.println("[PASS] IMU_TOE initialized.");

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, SPI, SD_SPI_FREQUENCY)) {
    Serial.println("[FAIL] SD mount failed.");
    return;
  }
  Serial.println("[PASS] SD mounted.");

  // 注意：会删除同名旧文件。重测前先备份！
  if (SD.exists(FILE_PATH)) {
    if (!SD.remove(FILE_PATH)) {
      Serial.println("[FAIL] Cannot remove old file.");
      return;
    }
  }
  File file = SD.open(FILE_PATH, FILE_WRITE);
  if (!file) {
    Serial.println("[FAIL] Cannot create CSV.");
    return;
  }

  file.println(
    "row_index,uptime_ms,"
    "top_ax,top_ay,top_az,top_gx,top_gy,top_gz,"
    "toe_ax,toe_ay,toe_az,toe_gx,toe_gy,toe_gz"
  );
  Serial.println("[INFO] Starting 600 samples...");

  uint32_t rowIndex = 0;
  uint32_t lastSampleTime = millis();
  uint32_t failedReads = 0;
  uint32_t failedWrites = 0;

  while (rowIndex < TARGET_ROWS) {
    uint32_t now = millis();
    if (now - lastSampleTime < SAMPLE_INTERVAL_MS) {
      delay(1);
      continue;
    }
    // 非补采策略：以当前时间作为下一周期基准
    lastSampleTime = now;

    ImuData top;
    ImuData toe;
    bool topOK = readImu(IMU_TOP_ADDR, top);
    bool toeOK = readImu(IMU_TOE_ADDR, toe);
    if (!topOK || !toeOK) {
      failedReads++;
      Serial.print("[WARN] IMU read failed at row ");
      Serial.println(rowIndex);
      continue;
    }

    char line[256];
    int length = snprintf(
      line, sizeof(line),
      "%lu,%lu,"
      "%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,"
      "%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
      (unsigned long)rowIndex,
      (unsigned long)now,
      top.ax, top.ay, top.az,
      top.gx, top.gy, top.gz,
      toe.ax, toe.ay, toe.az,
      toe.gx, toe.gy, toe.gz
    );
    if (length <= 0 || length >= (int)sizeof(line)) {
      Serial.println("[FAIL] CSV formatting failed.");
      failedWrites++;
      break;
    }

    size_t written = file.write((const uint8_t*)line, (size_t)length);
    if (written != (size_t)length) {
      Serial.println("[FAIL] SD write incomplete.");
      failedWrites++;
      break;
    }
    rowIndex++;
    if (rowIndex % 5 == 0) {
      file.flush();
    }
    if (rowIndex % 50 == 0) {
      Serial.print("[INFO] Rows written: ");
      Serial.println(rowIndex);
    }
  }

  file.flush();
  file.close();

  Serial.println();
  Serial.println("=== WRITE SUMMARY ===");
  Serial.print("Rows written: ");
  Serial.println(rowIndex);
  Serial.print("Failed IMU reads: ");
  Serial.println(failedReads);
  Serial.print("Failed writes: ");
  Serial.println(failedWrites);

  File checkFile = SD.open(FILE_PATH, FILE_READ);
  if (!checkFile) {
    Serial.println("[FAIL] Cannot reopen CSV.");
    return;
  }
  checkFile.readStringUntil('\n');  // 跳过 CSV 表头
  uint32_t verifiedRows = 0;
  while (checkFile.available()) {
    String line = checkFile.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) {
      continue;
    }
    verifiedRows++;
  }
  checkFile.close();

  Serial.print("Rows read back: ");
  Serial.println(verifiedRows);
  if (rowIndex == TARGET_ROWS &&
      verifiedRows == TARGET_ROWS &&
      failedReads == 0 &&
      failedWrites == 0) {
    Serial.println("[PASS] Dual IMU + SD integration test.");
  } else {
    Serial.println("[FAIL] Integration test incomplete.");
  }
  Serial.println("=== TEST FINISHED ===");
}

void loop() {
  // 单次测试在 setup() 中执行完成。
}
