#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

// Heltec WiFi LoRa 32 V3 (SX1262)
static const int LORA_SCK_PIN  = 9;
static const int LORA_MISO_PIN = 11;
static const int LORA_MOSI_PIN = 10;
static const int LORA_CS_PIN   = 8;  // NSS
static const int LORA_RST_PIN  = 12;
static const int LORA_BUSY_PIN = 13;
static const int LORA_DIO1_PIN = 14;

static const float    LORA_FREQ_MHZ = 915.0f;
static const uint16_t LORA_BW_KHZ   = 125;
static const uint8_t  LORA_SF       = 9;
static const uint8_t  LORA_CR       = 5;  // 4/5

static SPIClass loraSPI(FSPI);
static Module   loraModule(LORA_CS_PIN, LORA_DIO1_PIN, LORA_RST_PIN, LORA_BUSY_PIN, loraSPI);
static SX1262   lora(&loraModule);

static const size_t MAX_FIELDS = 16; // device_id + 15 telemetry fields

static bool initLoRa() {
  Serial.println("Init SX1262 LoRa RX");
  loraSPI.begin(LORA_SCK_PIN, LORA_MISO_PIN, LORA_MOSI_PIN, LORA_CS_PIN);

  int state = lora.begin(LORA_FREQ_MHZ);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print("LoRa begin failed, code ");
    Serial.println(state);
    return false;
  }

  lora.setSpreadingFactor(LORA_SF);
  lora.setBandwidth(LORA_BW_KHZ);
  lora.setCodingRate(LORA_CR);
  lora.setDio2AsRfSwitch(true);
  lora.startReceive();

  Serial.print("LoRa RX ready @ ");
  Serial.print(LORA_FREQ_MHZ);
  Serial.println(" MHz");
  return true;
}

static size_t splitCsv(char *buf, char *fields[], size_t maxFields) {
  size_t count = 0;
  char *p = buf;
  fields[count++] = p;
  while (*p && count < maxFields) {
    if (*p == ',') {
      *p = '\0';
      fields[count++] = p + 1;
    }
    ++p;
  }
  return count;
}

static bool validLatLon(const char *latStr, const char *lonStr) {
  if (!latStr || !*latStr || !lonStr || !*lonStr) return true;
  double lat = atof(latStr);
  double lon = atof(lonStr);
  return (lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  initLoRa();
}

void loop() {
  String payload;
  int state = lora.receive(payload);
  if (state == RADIOLIB_ERR_NONE) {
    int rssi = lora.getRSSI();
    float snr = lora.getSNR();
    uint32_t rxMs = millis();

    // Always emit the raw payload so logs are visible even if parsing fails.
    Serial.print("RAW,");
    Serial.println(payload);

    // Parse CSV in-place
    char buf[256];
    size_t len = payload.length();
    if (len >= sizeof(buf)) {
      lora.startReceive();
      return;
    }
    payload.toCharArray(buf, sizeof(buf));
    char *fields[MAX_FIELDS] = {0};
    size_t count = splitCsv(buf, fields, MAX_FIELDS);

    // Expect device_id + 15 telemetry fields (allow missing trailing fields)
    if (count >= 2 && validLatLon(fields[2], fields[3])) {
      const char *deviceId = fields[0];
      // Output: TLM1,device_id,rx_ms,rssi,snr,<original_payload>
      Serial.print("TLM1,");
      Serial.print(deviceId);
      Serial.print(",");
      Serial.print(rxMs);
      Serial.print(",");
      Serial.print(rssi);
      Serial.print(",");
      Serial.print(snr, 1);
      Serial.print(",");
      Serial.println(payload);
    }
  }

  if (state != RADIOLIB_ERR_NONE && state != RADIOLIB_ERR_RX_TIMEOUT) {
    Serial.print("LoRa RX error: ");
    Serial.println(state);
  }
  lora.startReceive();
}
