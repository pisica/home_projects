#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>

// Timestamped, device-tagged logging to Serial and a live telnet viewer
// (connect with `telnet <device-ip> 23`), plus a periodic heartbeat line so
// you can tell from the log alone that the device is still alive.
class DeviceLogger {
public:
  explicit DeviceLogger(const char *deviceName);

  // Starts NTP time sync (for human-readable timestamps) and the telnet
  // server. Call once WiFi is connected.
  void begin(const char *tzInfo);

  // Call every loop() iteration: services the telnet viewer connection and
  // fires the heartbeat log line on its interval.
  void loop();

  // Logs a message to Serial and, if connected, the telnet viewer.
  void log(const String &message);

private:
  String currentTimestamp();
  void handleTelnetClient();

  const char *_deviceName;
  WiFiServer _telnetServer;
  WiFiClient _telnetClient;
  unsigned long _lastHeartbeat = 0;
};
