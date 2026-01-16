#include <Arduino.h>
#include <NimBLEDevice.h>

// ========= EDIT THESE =========
static const char* BEACON_UUID  = "AAAAAAAA-BBBB-CCCC-DDDD-EEEEEEEEEEEE";
static const uint16_t BEACON_MAJOR = 1;
static const uint16_t BEACON_MINOR = 4;

// Try 8 first; if no blink, change to 10 and re-upload
#define LED_PIN 8
// ==============================

// Convert one hex char to value (0-15)
static uint8_t hexNibble(char c) {
  if (c >= '0' && c <= '9') return (uint8_t)(c - '0');
  if (c >= 'a' && c <= 'f') return (uint8_t)(c - 'a' + 10);
  if (c >= 'A' && c <= 'F') return (uint8_t)(c - 'A' + 10);
  return 0;
}

// Parse UUID string "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx" into 16 bytes
static bool parseUuid128(const char* s, uint8_t out[16]) {
  // Collect exactly 32 hex chars (ignore dashes)
  char hex[32];
  int j = 0;
  for (int i = 0; s[i] != '\0' && j < 32; i++) {
    if (s[i] == '-') continue;
    hex[j++] = s[i];
  }
  if (j != 32) return false;

  for (int i = 0; i < 16; i++) {
    out[i] = (hexNibble(hex[2 * i]) << 4) | hexNibble(hex[2 * i + 1]);
  }
  return true;
}

// Build iBeacon payload (Apple company ID not included here)
// Format: 0x02 0x15 + UUID(16) + major(2) + minor(2) + txPower(1)  => 23 bytes
static std::string makeIBeaconData(const char* uuidStr, uint16_t major, uint16_t minor, int8_t txPower) {
  uint8_t uuidBytes[16];
  if (!parseUuid128(uuidStr, uuidBytes)) {
    // If parsing fails, use all zeros so it still compiles/runs
    memset(uuidBytes, 0, sizeof(uuidBytes));
  }

  uint8_t data[23];
  data[0] = 0x02;
  data[1] = 0x15;
  memcpy(&data[2], uuidBytes, 16);

  data[18] = (major >> 8) & 0xFF;
  data[19] = major & 0xFF;
  data[20] = (minor >> 8) & 0xFF;
  data[21] = minor & 0xFF;
  data[22] = (uint8_t)txPower; // typical -59

  return std::string((char*)data, sizeof(data));
}

void setup() {
  // LED alive indicator
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Optional serial
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32-C3 iBeacon + LED alive");

  // BLE init
  NimBLEDevice::init("");
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();

  // Apple company ID = 0x004C (little-endian in packet => 0x4C 0x00)
  std::string ibeacon = makeIBeaconData(BEACON_UUID, BEACON_MAJOR, BEACON_MINOR, -59);

  NimBLEAdvertisementData ad;
  ad.setManufacturerData(std::string("\x4C\x00", 2) + ibeacon);

  adv->setAdvertisementData(ad);
  adv->setMinInterval(160); // 100ms
  adv->setMaxInterval(160);

  adv->start();
}

void loop() {
  // Blink once per second
  digitalWrite(LED_PIN, HIGH);
  delay(300);
  digitalWrite(LED_PIN, LOW);
  delay(700);
}
