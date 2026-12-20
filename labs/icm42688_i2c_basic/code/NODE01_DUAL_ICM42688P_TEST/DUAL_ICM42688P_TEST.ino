#include <Wire.h>

#define I2C_SDA 8
#define I2C_SCL 9

// 两颗 ICM 的 I2C 地址
#define IMU_TOP_ADDR 0x68
#define IMU_TOE_ADDR 0x69

// ICM-42688-P 寄存器
#define PWR_MGMT0       0x4E
#define ACCEL_DATA_X1   0x1F

// 当前默认量程对应的灵敏度
const float ACCEL_SCALE = 2048.0f;   // LSB/g
const float GYRO_SCALE  = 16.4f;     // LSB/(deg/s)


// ==================================================
// 向指定 I2C 设备的某个寄存器写入 1 byte
// ==================================================
bool writeRegister(
  uint8_t addr,
  uint8_t reg,
  uint8_t value
) {

  Wire.beginTransmission(addr);

  // 指定寄存器地址
  Wire.write(reg);

  // 写入配置值
  Wire.write(value);

  uint8_t error = Wire.endTransmission();

  return error == 0;
}


// ==================================================
// 从指定 I2C 设备的某个寄存器开始连续读取
// ==================================================
bool readRegisters(
  uint8_t addr,
  uint8_t startReg,
  uint8_t* buffer,
  uint8_t length
) {

  Wire.beginTransmission(addr);

  // 指定开始读取的寄存器
  Wire.write(startReg);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  uint8_t count = Wire.requestFrom(
    addr,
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


// ==================================================
// 打印一颗 IMU 的六轴数据
// ==================================================
void printImuData(
  const char* name,
  uint8_t* data
) {

  // ------------------------------
  // 1. 拼接 16-bit raw 数据
  // ------------------------------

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


  // ------------------------------
  // 2. raw → 物理量
  // ------------------------------

  float accelX_g = accelX / ACCEL_SCALE;
  float accelY_g = accelY / ACCEL_SCALE;
  float accelZ_g = accelZ / ACCEL_SCALE;

  float gyroX_dps = gyroX / GYRO_SCALE;
  float gyroY_dps = gyroY / GYRO_SCALE;
  float gyroZ_dps = gyroZ / GYRO_SCALE;


  // ------------------------------
  // 3. 打印
  // ------------------------------

  Serial.println();
  Serial.print("===== ");
  Serial.print(name);
  Serial.println(" =====");


  Serial.print("RAW ACC ");

  Serial.print("X=");
  Serial.print(accelX);

  Serial.print(" Y=");
  Serial.print(accelY);

  Serial.print(" Z=");
  Serial.println(accelZ);


  Serial.print("RAW GYRO ");

  Serial.print("X=");
  Serial.print(gyroX);

  Serial.print(" Y=");
  Serial.print(gyroY);

  Serial.print(" Z=");
  Serial.println(gyroZ);


  Serial.print("ACC[g] ");

  Serial.print("X=");
  Serial.print(accelX_g, 3);

  Serial.print(" Y=");
  Serial.print(accelY_g, 3);

  Serial.print(" Z=");
  Serial.println(accelZ_g, 3);


  Serial.print("GYRO[dps] ");

  Serial.print("X=");
  Serial.print(gyroX_dps, 3);

  Serial.print(" Y=");
  Serial.print(gyroY_dps, 3);

  Serial.print(" Z=");
  Serial.println(gyroZ_dps, 3);
}


void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println(
    "=== NODE-01 Dual ICM-42688-P Test ==="
  );


  // ==================================================
  // 1. 初始化 I2C
  // ==================================================

  Wire.begin(
    I2C_SDA,
    I2C_SCL
  );


  // ==================================================
  // 2. 开启 IMU_TOP
  //
  // PWR_MGMT0 = 0x0F
  // Accel + Gyro 都进入 Low Noise
  // ==================================================

  Serial.println("[1] Enabling IMU_TOP...");

  // TODO 1
  //
  // 使用 writeRegister()
  //
  // 参数应该是：
  // IMU_TOP_ADDR
  // PWR_MGMT0
  // 0x0F
  //
  // 如果返回 false：
  // 输出 [FAIL] IMU_TOP configuration failed.
  // 然后 return
  if(!writeRegister(IMU_TOP_ADDR,PWR_MGMT0,0x0F)){
    Serial.println("[FAIL] IMU_TOP configuration failed.");
    return;
  }


  // ==================================================
  // 3. 开启 IMU_TOE
  // ==================================================

  Serial.println("[2] Enabling IMU_TOE...");

  // TODO 2
  //
  // 和上面基本一样
  //
  // 但是设备地址要改成：
  // IMU_TOE_ADDR
  if(!writeRegister(IMU_TOE_ADDR,PWR_MGMT0,0x0F)){
    Serial.println("[FAIL] IMU_TOP configuration failed.");
    return;
  }



  delay(50);

  Serial.println("[PASS] Both IMUs enabled.");
}


void loop() {

  // 第一颗的数据缓冲区
  uint8_t topData[12];

  // 第二颗的数据缓冲区
  uint8_t toeData[12];


  // ==================================================
  // 4. 读取 IMU_TOP
  // ==================================================

  // TODO 3
  //
  // 调用 readRegisters()
  //
  // 从：
  // IMU_TOP_ADDR
  //
  // 的：
  // ACCEL_DATA_X1 这个忘记是什么意思了
  //
  // 开始读取：
  // 12 byte
  //
  // 放进：
  // topData
  //
  // 把返回结果保存到：
  //
  // bool topOK
  bool topOK=readRegisters(IMU_TOP_ADDR,ACCEL_DATA_X1,topData,12);


  // ==================================================
  // 5. 读取 IMU_TOE
  // ==================================================

  // TODO 4
  //
  // 和上面相同
  //
  // 只是：
  // IMU_TOE_ADDR
  // toeData
  //
  // 把结果保存到：
  //
  // bool toeOK
 bool toeOK=readRegisters(IMU_TOE_ADDR,ACCEL_DATA_X1,toeData,12);


  // ==================================================
  // 6. 判断两颗是否读取成功
  // ==================================================

  // TODO 5
  //
  // 如果 topOK 为 false：
  //
  // [FAIL] IMU_TOP read failed.
  //
  // 如果 toeOK 为 false：
  //
  // [FAIL] IMU_TOE read failed.
  //
  // 如果任何一颗失败：
  // delay(500);
  // return;
  if(!toeOK){
    Serial.println("[FAIL] IMU_TOE read failed.");
  }
  if(!topOK){
    Serial.println("[FAIL] IMU_TOP read failed.");
  }
  if(!toeOK||!topOK){
    delay(500);
    return;
  }


  // ==================================================
  // 7. 两颗都成功后打印
  // ==================================================

  printImuData(
    "IMU_TOP 0x68",
    topData
  );

  printImuData(
    "IMU_TOE 0x69",
    toeData
  );


  Serial.println("------------------------------");

  delay(2000);
}