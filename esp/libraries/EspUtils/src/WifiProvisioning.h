#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiManager.h>

#include "DeviceLogger.h"

// WiFi provisioning via a one-time captive portal (the password never lives
// in source; the ESP8266 SDK persists it in flash across reflashes), plus
// ArduinoOTA firmware updates once connected. If provisioning fails, retries
// in the background every hour without blocking anything else.
class WifiProvisioning {
public:
  WifiProvisioning(DeviceLogger &logger, const char *deviceName, const char *setupApName,
                    const char *otaPassword, const char *tzInfo);

  // Call once from setup(), after any pinMode() calls: puts WiFi in station
  // mode and makes the first (non-blocking) connection attempt.
  void begin();

  // Call every loop() iteration: services the portal, retries hourly while
  // unconnected, and handles pending OTA updates.
  void loop();

  bool isConnected() const;

private:
  void attemptConnection();
  void enableWifiDependentServices();

  DeviceLogger &_logger;
  const char *_deviceName;
  const char *_setupApName;
  const char *_otaPassword;
  const char *_tzInfo;

  WiFiManager _wm;
  bool _wifiConnected = false;
  unsigned long _lastWifiAttempt = 0;
};
