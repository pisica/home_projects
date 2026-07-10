#include <espnow.h>
#include <DeviceLogger.h>
#include <WifiProvisioning.h>

// POSIX TZ string (handles PST/PDT DST switchover automatically).
const char *TZ_INFO = "PST8PDT,M3.2.0,M11.1.0";

const char *DEVICE_NAME = "esp-irrigation-receiver";

// secrets.h is gitignored (see secrets.h.example) so real values never get
// committed. Copy the example and fill it in.
#include "secrets.h"

typedef struct struct_message {
  char text[32];
} struct_message;

struct_message incomingMessage;

unsigned long lastReceived = 0;
const unsigned long signalTimeout = 10000; // ms without a message before D1 is forced LOW

DeviceLogger logger(DEVICE_NAME);
WifiProvisioning wifi(logger, DEVICE_NAME, "IrrigationReceiver-Setup", OTA_PASSWORD, TZ_INFO);

void onDataRecv(uint8_t *mac, uint8_t *incomingData, uint8_t len) {
  memcpy(&incomingMessage, incomingData, sizeof(incomingMessage));

  logger.log("Received: " + String(incomingMessage.text));

  if (strcmp(incomingMessage.text, "IRRIGATE_ON") == 0) {
    lastReceived = millis();
    digitalWrite(D1, HIGH);
  }
}

void setup() {
  Serial.begin(115200);
  logger.log("Setup starting");

  pinMode(D1, OUTPUT);
  digitalWrite(D1, LOW);

  wifi.begin();

  if (esp_now_init() != 0) {
    logger.log("ESP-NOW init failed");
    logger.log("Setup finished with errors");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_SLAVE);
  esp_now_register_recv_cb(onDataRecv);

  logger.log("Setup finished");
}

void loop() {
  wifi.loop();
  logger.loop();

  // shut irrigation off if no IRRIGATE_ON signal received within signalTimeout
  if (digitalRead(D1) == HIGH && millis() - lastReceived > signalTimeout) {
    digitalWrite(D1, LOW);
    logger.log("IRRIGATE_OFF (timeout)");
  }
}
