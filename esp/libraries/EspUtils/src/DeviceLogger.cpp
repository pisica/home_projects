#include "DeviceLogger.h"

#include <time.h>

namespace {
const time_t NTP_SYNC_THRESHOLD = 1600000000; // ~Sept 2020; below this, NTP hasn't synced yet

// Change this to adjust how often the heartbeat logs; everything else
// (millis()-based comparisons) derives from it in milliseconds.
const unsigned long HEARTBEAT_INTERVAL_SECONDS = 10;// * 60; // 10 minutes
const unsigned long HEARTBEAT_INTERVAL_MS = HEARTBEAT_INTERVAL_SECONDS * 1000UL;
} // namespace

DeviceLogger::DeviceLogger(const char *deviceName)
  : _deviceName(deviceName), _telnetServer(23) {
}

void DeviceLogger::begin(const char *tzInfo) {
  configTzTime(tzInfo, "pool.ntp.org", "time.nist.gov"); // syncs in the background
  _telnetServer.begin();
  _telnetServer.setNoDelay(true);
}

// Reads as 1970 until NTP has synced (e.g. still early in boot, or WiFi never
// connected); report that plainly instead of a real-looking timestamp.
String DeviceLogger::currentTimestamp() {
  time_t now = time(nullptr);
  if (now < NTP_SYNC_THRESHOLD) {
    return "syncing NTP...";
  }
  char buf[20];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
  return String(buf);
}

void DeviceLogger::log(const String &message) {
  String line = "[" + String(_deviceName) + "] " + currentTimestamp() + " " + message;
  Serial.println(line);
  if (_telnetClient && _telnetClient.connected()) {
    _telnetClient.println(line);
  }
}

// Accepts one telnet viewer at a time; connect with `telnet <device-ip> 23`.
void DeviceLogger::handleTelnetClient() {
  // Proactively release a viewer that has disconnected, instead of leaving
  // the socket half-closed on our end until something else reclaims it
  // (that lingering close is what makes the client-side `telnet` hang).
  if (_telnetClient && !_telnetClient.connected()) {
    _telnetClient.stop();
  }

  if (!_telnetServer.hasClient()) {
    return;
  }
  if (_telnetClient && _telnetClient.connected()) {
    _telnetServer.available().stop(); // already have a viewer, reject the new one
  } else {
    _telnetClient = _telnetServer.available();
  }
}

void DeviceLogger::loop() {
  handleTelnetClient();

  if (millis() - _lastHeartbeat >= HEARTBEAT_INTERVAL_MS) {
    _lastHeartbeat = millis();
    log("Heartbeat (WiFi channel " + String(WiFi.channel()) + ")");
  }
}
