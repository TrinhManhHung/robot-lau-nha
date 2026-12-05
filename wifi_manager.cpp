#include "wifi_manager.h"
#include <WiFi.h>
#include "config.h"
#include "secrets.h"

namespace {

// Lan cuoi con ket noi / lan cuoi goi WiFi.begin()
uint32_t lastBeginMs = 0;

}  // namespace

void wifiInit() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastBeginMs = millis();
}

void wifiUpdate() {
  uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    lastBeginMs = now;
    return;
  }

  // Tu dong ket noi lai cua ESP32 doi khi bi ket -> mat ket noi qua WIFI_RETRY_MS thi thu lai thu cong
  if (now - lastBeginMs >= WIFI_RETRY_MS) {
    lastBeginMs = now;
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

bool wifiConnected() {
  return WiFi.status() == WL_CONNECTED;
}
