#include <espnow.h>
#include <DeviceLogger.h>
#include <WifiProvisioning.h>

// POSIX TZ string (handles PST/PDT DST switchover automatically).
const char *TZ_INFO = "PST8PDT,M3.2.0,M11.1.0";

const char *DEVICE_NAME = "esp-irrigation-transmitter";

// secrets.h is gitignored (see secrets.h.example) so real values never get
// committed. Copy the example and fill it in.
#include "secrets.h"

uint8_t receiverMac[] = RECEIVER_MAC;

typedef struct struct_message {
  char text[32];
} struct_message;

struct_message outgoingMessage;

unsigned long lastSend = 0;
const unsigned long sendInterval = 1000; // ms between send bursts while D1 is LOW (signal active)
const int sendBurstCount = 3; // repeats per burst, to tolerate a lossy RF link
const unsigned long sendBurstSpacing = 20; // ms between repeats within a burst

DeviceLogger logger(DEVICE_NAME);
WifiProvisioning wifi(logger, DEVICE_NAME, "IrrigationTransmitter-Setup", OTA_PASSWORD, TZ_INFO);

void onDataSent(uint8_t *mac, uint8_t sendStatus) {
  logger.log(sendStatus == 0 ? "Send OK" : "Send FAIL");
}

void setup() {
  Serial.begin(115200);
  logger.log("Setup starting");

  // PC817 output is active-low (pulls toward 0V when the 24V signal is
  // present); the opto module provides its own pull-up to 3V3.
  pinMode(D1, INPUT);

  wifi.begin();

  if (esp_now_init() != 0) {
    logger.log("ESP-NOW init failed");
    logger.log("Setup finished with errors");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(receiverMac, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
  esp_now_register_send_cb(onDataSent);

  strcpy(outgoingMessage.text, "IRRIGATE_ON");

  logger.log("Setup finished");
}

void loop() {
  wifi.loop();
  logger.loop();

  if (digitalRead(D1) == LOW && millis() - lastSend >= sendInterval) {
    lastSend = millis();
    logger.log("Sending IRRIGATE_ON (burst of " + String(sendBurstCount) + ")");
    for (int i = 0; i < sendBurstCount; i++) {
      esp_now_send(receiverMac, (uint8_t *)&outgoingMessage, sizeof(outgoingMessage));
      if (i < sendBurstCount - 1) {
        delay(sendBurstSpacing);
      }
    }
  }
}
