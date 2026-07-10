#include "WifiProvisioning.h"

#include <ArduinoOTA.h>

namespace {
const unsigned long WIFI_RETRY_INTERVAL = 60UL * 60 * 1000; // retry provisioning hourly while unconnected
} // namespace

WifiProvisioning::WifiProvisioning(DeviceLogger &logger, const char *deviceName, const char *setupApName,
                                    const char *otaPassword, const char *tzInfo)
  : _logger(logger), _deviceName(deviceName), _setupApName(setupApName),
    _otaPassword(otaPassword), _tzInfo(tzInfo) {
}

bool WifiProvisioning::isConnected() const {
  return _wifiConnected;
}

void WifiProvisioning::enableWifiDependentServices() {
  _logger.begin(_tzInfo);

  ArduinoOTA.setHostname(_deviceName);
  ArduinoOTA.setPassword(_otaPassword);
  ArduinoOTA.onStart([this]() { _logger.log("OTA update starting"); });
  ArduinoOTA.onEnd([this]() { _logger.log("OTA update complete, rebooting"); });
  ArduinoOTA.onError([this](ota_error_t error) { _logger.log("OTA update failed, error " + String(error)); });
  ArduinoOTA.begin();
}

// Tries to connect/provision WiFi without blocking the caller for more than
// the initial connect attempt: if there's no usable saved network, the setup
// portal is served in the background via wm.process() from loop() instead of
// blocking here, so time-sensitive device logic comes up immediately regardless.
void WifiProvisioning::attemptConnection() {
  _lastWifiAttempt = millis();
  _logger.log("Attempting WiFi connection...");
  _wifiConnected = _wm.autoConnect(_setupApName);
  // Channel isn't logged here: this line can only ever reach Serial, never
  // telnet (the telnet server doesn't exist yet at this point on first
  // connect), so the channel is reported in the heartbeat instead, which is
  // reliably visible over telnet.
  _logger.log(_wifiConnected ? "WiFi connected" : "WiFi connection failed, will retry in the background / hourly");
  if (_wifiConnected) {
    enableWifiDependentServices();
  }
}

void WifiProvisioning::begin() {
  WiFi.mode(WIFI_STA);
  WiFi.hostname(_deviceName); // must be set before connecting so it's included in the DHCP request
  // Modem sleep (the default once connected to an AP) periodically powers
  // the radio down between beacon intervals, which can silently drop
  // incoming/outgoing ESP-NOW packets. Keep the radio always-on instead.
  WiFi.setSleepMode(WIFI_NONE_SLEEP);

  _wm.setConnectTimeout(15);
  _wm.setConfigPortalTimeout(180);
  _wm.setConfigPortalBlocking(false); // don't stall the caller while the portal is open
  attemptConnection();
}

void WifiProvisioning::loop() {
  _wm.process(); // services the setup portal in the background when it's open

  if (!_wifiConnected && !_wm.getConfigPortalActive() && millis() - _lastWifiAttempt >= WIFI_RETRY_INTERVAL) {
    attemptConnection();
  }

  ArduinoOTA.handle();
}
