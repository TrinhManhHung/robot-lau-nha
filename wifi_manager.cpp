#include "wifi_manager.h"
#include <WiFi.h>
#include <WiFiManager.h>   // thu vien "WiFiManager" (tzapu)
#include "config.h"

namespace {
uint32_t lastBeginMs = 0;
}

void wifiInit() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  WiFiManager wm;
  wm.setConnectTimeout(15);       // cho toi da 15s de vao WiFi cu (neu co)
  // Tu doc WiFi da luu; neu chua co / ket noi that bai -> phat AP de dien thoai vao setting
  wm.autoConnect("RobotLauNha-Setup", "12345678");

  lastBeginMs = millis();
}

void wifiUpdate() {
    uint32_t now = millis();

    if (WiFi.status() == WL_CONNECTED) {
        lastBeginMs = now;
        return;
    }

    if (now - lastBeginMs >= WIFI_RETRY_MS) {
        lastBeginMs = now;
        WiFi.reconnect();
    }
}

bool wifiConnected() {
  return WiFi.status() == WL_CONNECTED;
}