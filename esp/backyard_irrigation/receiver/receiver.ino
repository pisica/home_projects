#include <ESP8266WiFi.h>
#include <espnow.h>

typedef struct struct_message {
  char text[32];
} struct_message;

struct_message incomingMessage;

unsigned long lastReceived = 0;
const unsigned long signalTimeout = 1500; // ms without a message before D1 is forced LOW

void logTimestamped(const String &message) {
  Serial.print(millis());
  Serial.print("ms: ");
  Serial.println(message);
}

void onDataRecv(uint8_t *mac, uint8_t *incomingData, uint8_t len) {
  memcpy(&incomingMessage, incomingData, sizeof(incomingMessage));

  logTimestamped("Received: " + String(incomingMessage.text));

  if (strcmp(incomingMessage.text, "IRRIGATE_ON") == 0) {
    lastReceived = millis();
    digitalWrite(D1, HIGH);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(D1, OUTPUT);
  digitalWrite(D1, LOW);

  WiFi.mode(WIFI_STA);
  // Serial.println(WiFi.macAddress());

  if (esp_now_init() != 0) {
    logTimestamped("ESP-NOW init failed");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_SLAVE);
  esp_now_register_recv_cb(onDataRecv);
}

void loop() {
  if (digitalRead(D1) == HIGH && millis() - lastReceived > signalTimeout) {
    digitalWrite(D1, LOW);
    logTimestamped("IRRIGATE_OFF (timeout)");
  }
}
