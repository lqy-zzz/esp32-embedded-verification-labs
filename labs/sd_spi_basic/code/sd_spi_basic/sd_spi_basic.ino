#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

// NODE-01 ESP32-S3 + SPI MicroSD 基础读写复现实验
// 说明：此程序根据已通过的基本读写流程重新整理，
// 并非声称是当日烧录的原始代码逐字备份。

#define SD_CS   10
#define SD_MOSI 11
#define SD_SCK  12
#define SD_MISO 13

const uint32_t SD_SPI_FREQUENCY = 1000000;  // 1 MHz，优先稳定性
const char* TEST_FILE = "/sd_basic_test.txt";
const char* EXPECTED_LINE_1 = "NODE-01 SD SPI basic test";
const char* EXPECTED_LINE_2 = "value=12345";

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 SD SPI Basic Test (Replay) ===");

  // 先按 NODE-01 冻结引脚建立 SPI 总线
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  // 初始化 SD 卡和文件系统
  if (!SD.begin(SD_CS, SPI, SD_SPI_FREQUENCY)) {
    Serial.println("[FAIL] SD mount failed.");
    Serial.println("=== TEST FINISHED ===");
    return;
  }
  Serial.println("[PASS] SD mounted.");

  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("[FAIL] Card not detected.");
    return;
  }

  Serial.print("[INFO] Card type: ");
  if (cardType == CARD_MMC) {
    Serial.println("MMC");
  } else if (cardType == CARD_SD) {
    Serial.println("SDSC");
  } else if (cardType == CARD_SDHC) {
    Serial.println("SDHC/SDXC");
  } else {
    Serial.println("Unknown");
  }

  Serial.print("[INFO] Card size (MB): ");
  Serial.println((uint32_t)(SD.cardSize() / (1024ULL * 1024ULL)));

  // 本实验只覆盖自己的专用测试文件；请事先备份旧数据
  if (SD.exists(TEST_FILE) && !SD.remove(TEST_FILE)) {
    Serial.println("[FAIL] Could not remove old test file.");
    return;
  }

  // 创建、写入
  File file = SD.open(TEST_FILE, FILE_WRITE);
  if (!file) {
    Serial.println("[FAIL] Cannot open file for writing.");
    return;
  }

  size_t n1 = file.println(EXPECTED_LINE_1);
  size_t n2 = file.println(EXPECTED_LINE_2);
  file.flush();
  file.close();

  if (n1 == 0 || n2 == 0) {
    Serial.println("[FAIL] File write API reported zero bytes.");
    return;
  }
  Serial.println("[PASS] File write completed.");

  // 再次打开并逐行比较，避免只凭“文件存在”就判定成功
  File readFile = SD.open(TEST_FILE, FILE_READ);
  if (!readFile) {
    Serial.println("[FAIL] Cannot reopen file for reading.");
    return;
  }

  String line1 = readFile.readStringUntil('\n');
  String line2 = readFile.readStringUntil('\n');
  String extra = readFile.readStringUntil('\n');
  readFile.close();

  line1.trim();
  line2.trim();
  extra.trim();

  if (line1 != EXPECTED_LINE_1 || line2 != EXPECTED_LINE_2 || extra.length() != 0) {
    Serial.println("[FAIL] Readback content mismatch.");
    Serial.print("[DEBUG] line1: "); Serial.println(line1);
    Serial.print("[DEBUG] line2: "); Serial.println(line2);
    return;
  }

  Serial.println("[PASS] File readback matched.");
  Serial.println("[PASS] SD SPI basic read/write test.");
  Serial.println("=== TEST FINISHED ===");
}

void loop() {
  // 本测试只在 setup() 中执行一次
}
