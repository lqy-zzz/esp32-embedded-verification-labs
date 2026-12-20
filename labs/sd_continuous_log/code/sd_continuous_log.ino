#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

// NODE-01 | MicroSD SPI continuous logging test
// This sketch is reconstructed from the tested flow and observed serial log.
// It is NOT asserted to be the exact original source flashed for the screenshot.

#define SD_CS   10
#define SD_MOSI 11
#define SD_SCK  12
#define SD_MISO 13

const uint32_t SD_SPI_FREQUENCY = 1000000;
const uint32_t SAMPLE_INTERVAL_MS = 200;
const uint32_t TARGET_ROWS = 600;
const char* FILE_PATH = "/sd_continuous_test.csv";
const char* CSV_HEADER = "row_index,uptime_ms,test_value";

// Parse exactly 3 unsigned decimal numbers separated by commas.
// Parsing a line successfully is not the same as validating its timing.
bool parseCsvRow(const String& line,
                 uint32_t& rowIndex,
                 uint32_t& uptimeMs,
                 uint32_t& testValue) {
  unsigned long parsedRow = 0;
  unsigned long parsedTime = 0;
  unsigned long parsedValue = 0;
  char unexpected = '\0';

  // The fourth conversion catches extra non-whitespace trailing content.
  const int count = sscanf(line.c_str(), "%lu,%lu,%lu %c",
                           &parsedRow, &parsedTime, &parsedValue,
                           &unexpected);
  if (count != 3) {
    return false;
  }

  rowIndex = (uint32_t)parsedRow;
  uptimeMs = (uint32_t)parsedTime;
  testValue = (uint32_t)parsedValue;
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== NODE-01 SD Continuous Log Test ===");

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  if (!SD.begin(SD_CS, SPI, SD_SPI_FREQUENCY)) {
    Serial.println("[FAIL] SD mount failed.");
    return;
  }
  Serial.println("[PASS] SD mounted.");

  // CAUTION: a previous file at this path is deleted.
  if (SD.exists(FILE_PATH) && !SD.remove(FILE_PATH)) {
    Serial.println("[FAIL] Cannot remove old CSV.");
    return;
  }

  File file = SD.open(FILE_PATH, FILE_WRITE);
  if (!file) {
    Serial.println("[FAIL] Cannot create CSV.");
    return;
  }

  const size_t headerBytes = file.println(CSV_HEADER);
  if (headerBytes == 0) {
    file.close();
    Serial.println("[FAIL] CSV header write failed.");
    return;
  }

  Serial.println("[1] Starting continuous logging...");

  uint32_t rowIndex = 0;
  uint32_t lastSampleTime = millis();
  bool writeOK = true;

  while (rowIndex < TARGET_ROWS) {
    const uint32_t now = millis();

    if ((uint32_t)(now - lastSampleTime) < SAMPLE_INTERVAL_MS) {
      delay(1);
      continue;
    }

    // Maintain the planned sampling rhythm (periodic schedule).
    // If execution stalls, this can cause catch-up iterations.
    lastSampleTime += SAMPLE_INTERVAL_MS;

    // Deterministic test value allows checking the CSV content later.
    const uint32_t testValue = rowIndex * 3U + 7U;
    char line[80];

    const int length = snprintf(line, sizeof(line), "%lu,%lu,%lu\n",
                                (unsigned long)rowIndex,
                                (unsigned long)now,
                                (unsigned long)testValue);
    if (length <= 0 || length >= (int)sizeof(line)) {
      Serial.println("[FAIL] CSV formatting failed.");
      writeOK = false;
      break;
    }

    const size_t written = file.write((const uint8_t*)line, (size_t)length);
    if (written != (size_t)length) {
      Serial.println("[FAIL] Incomplete SD write.");
      writeOK = false;
      break;
    }

    rowIndex++;

    if (rowIndex % 5 == 0) {
      file.flush(); // Buffer flush is NOT a power-loss guarantee.
    }

    if (rowIndex % 50 == 0) {
      Serial.print("Rows written: ");
      Serial.println(rowIndex);
    }
  }

  file.flush();
  file.close();
  Serial.println("[2] File closed.");
  Serial.print("Total rows written: ");
  Serial.println(rowIndex);

  if (!writeOK || rowIndex != TARGET_ROWS) {
    Serial.println("[FAIL] Continuous logging incomplete.");
    Serial.println("=== TEST FINISHED ===");
    return;
  }

  File readFile = SD.open(FILE_PATH, FILE_READ);
  if (!readFile) {
    Serial.println("[FAIL] Cannot reopen CSV.");
    return;
  }

  String header = readFile.readStringUntil('\n');
  header.trim();
  if (header != CSV_HEADER) {
    readFile.close();
    Serial.println("[FAIL] CSV header mismatch.");
    return;
  }

  uint32_t verifiedRows = 0;
  bool contentOK = true;

  while (readFile.available()) {
    String lineText = readFile.readStringUntil('\n');
    lineText.trim();
    if (lineText.length() == 0) {
      contentOK = false; // Empty data rows are unexpected in this test.
      break;
    }

    uint32_t actualIndex = 0;
    uint32_t actualUptime = 0;
    uint32_t actualValue = 0;
    if (!parseCsvRow(lineText, actualIndex, actualUptime, actualValue) ||
        actualIndex != verifiedRows ||
        actualValue != verifiedRows * 3U + 7U) {
      contentOK = false;
      Serial.print("[FAIL] CSV content mismatch at row ");
      Serial.println(verifiedRows);
      break;
    }

    // uptime_ms is parsed, but interval jitter/accuracy is not verified here.
    (void)actualUptime;
    verifiedRows++;
  }

  readFile.close();
  Serial.println("[3] Verification completed.");
  Serial.print("Rows verified: ");
  Serial.println(verifiedRows);

  if (contentOK && verifiedRows == TARGET_ROWS) {
    Serial.println("[PASS] Continuous logging verified.");
  } else {
    Serial.println("[FAIL] Verification failed.");
  }

  Serial.println("=== TEST FINISHED ===");
}

void loop() {
  // The test runs once in setup().
}
