#include <ESP8266WiFi.h>
#include <espnow.h>

// receiver_mac.h is gitignored (see receiver_mac.h.example) so the real
// MAC address never gets committed. Copy the example and fill it in.
#include "receiver_mac.h"

uint8_t receiverMac[] = RECEIVER_MAC;

typedef struct struct_message {
  char text[32];
} struct_message;

struct_message outgoingMessage;

int input;
bool wasActive = false;
unsigned long lastSend = 0;
const unsigned long sendInterval = 500; // ms between sends while D1 is LOW (signal active)

void logTimestamped(const String &message) {
  Serial.print(millis());
  Serial.print("ms: ");
  Serial.println(message);
}

void onDataSent(uint8_t *mac, uint8_t sendStatus) {
  logTimestamped(sendStatus == 0 ? "Send OK" : "Send FAIL");
}

void setup() {
  Serial.begin(115200);
  // PC817 output is active-low (pulls toward 0V when the 24V signal is
  // present); the pull-up gives D1 a defined idle state instead of floating.
  pinMode(D1, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != 0) {
    logTimestamped("ESP-NOW init failed");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(receiverMac, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
  esp_now_register_send_cb(onDataSent);

  strcpy(outgoingMessage.text, "IRRIGATE_ON");
}

void loop() {
  input = digitalRead(D1);

  if (input == LOW) {
    wasActive = true;

    if (millis() - lastSend >= sendInterval) {
      lastSend = millis();
      logTimestamped("Sending IRRIGATE_ON");
      esp_now_send(receiverMac, (uint8_t *)&outgoingMessage, sizeof(outgoingMessage));
    }
  } else if (wasActive) {
    wasActive = false;
    logTimestamped("IRRIGATE_OFF");
  }
}
