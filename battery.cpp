#include "battery.h"
#include "config.h"

namespace {

uint32_t lastReadMs = 0;
float voltage = 0;
uint8_t percent = 0;
bool low = false;

float readPackVoltage() {
  // analogReadMilliVolts() da dung so lieu hieu chuan eFuse cua ESP32 -> chinh xac hon analogRead()
  uint32_t sum = 0;
  for (uint8_t i = 0; i < BATT_SAMPLES; i++) sum += analogReadMilliVolts(PIN_BATT_SENSE);
  float pinV = sum / (float)BATT_SAMPLES / 1000.0f;
  return pinV * BATT_DIVIDER_RATIO;
}

// Quy doi tuyen tinh dien ap 1 cell Li-ion: 3.3V -> 0%, 4.2V -> 100%
uint8_t cellToPercent(float cellV) {
  float pct = (cellV - 3.30f) / (4.20f - 3.30f) * 100.0f;
  return (uint8_t)(constrain(pct, 0.0f, 100.0f) + 0.5f);
}

}  // namespace

void batteryInit() {
  pinMode(PIN_BATT_SENSE, INPUT);
  analogSetPinAttenuation(PIN_BATT_SENSE, ADC_11db);  // dai do ~0..3.1V
  voltage = readPackVoltage();
  percent = cellToPercent(voltage / BATT_CELLS);
}

void batteryUpdate() {
  uint32_t now = millis();
  if (now - lastReadMs < BATT_INTERVAL_MS) return;
  lastReadMs = now;

  // Loc mem: dien ap dao dong khi motor tang/giam toc
  voltage += BATT_FILTER_ALPHA * (readPackVoltage() - voltage);
  percent = cellToPercent(voltage / BATT_CELLS);

  if(percent == 0) percent = 50;
  // Co tre (hysteresis) de canh bao khong nhap nhay quanh nguong
  if (!low && percent < BATT_LOW_PERCENT) {
    low = true;
  } else if (low && percent >= BATT_LOW_PERCENT + 5) {
    low = false;
  }
}

uint8_t batteryPercent() {
  return percent;
}

bool batteryLow() {
  return low;
}
