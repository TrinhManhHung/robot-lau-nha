#pragma once
#include <Arduino.h>

// Ket noi MQTT toi backend: nhan lenh dieu khien, gui telemetry.
// Goi sau wifiInit(). onCommand duoc goi moi khi ap dung xong 1 lenh tu backend.
void mqttInit(void (*onCommand)());

// Goi lien tuc trong loop()
void mqttUpdate();

// Ket thuc task hien tai (lenh STOP / ve dock / pin yeu) -> bao COMPLETED len backend
void mqttFinishTask();

// Gui canh bao len backend (topic .../robots/{id}/alerts).
// Chua ket noi MQTT / chua co gio NTP -> bo qua.
void mqttAlert(const char* title, const char* message);