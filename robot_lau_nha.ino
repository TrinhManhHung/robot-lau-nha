// Robot hut bui / lau nha - ESP32 + L298N + 3x HC-SR04 + TCRT5000 + VS1838B
// Chuc nang: AUTO (tu di phu kin nha, tranh vat can, chong roi), ve dock theo den IR,
// dieu khien tay, dieu khien tu xa qua MQTT.
// Quat hut + 2 choi quet: 1 relay o D17, tu bat khi robot lam viec (xem cleaning.cpp)
//
// Lenh qua Serial Monitor (115200, gui tung ky tu):
//   g : bat dau che do AUTO (tu di, tranh vat can)
//   h : ve dock (tim den IR cua dock bang VS1838B o D16; thay LED GAN + vat can -> dung)
//   (Dang AUTO ma pin yeu -> tu ve dock, nguong BATT_LOW_PERCENT trong config.h)
//   x : dung
//   w/s/a/d : dieu khien tay tien / lui / trai / phai
//
// Dieu khien tu xa qua MQTT (backend): xem mqtt_client.cpp, cau hinh trong config.h / secrets.h

#include "config.h"
#include "types.h"
#include "motor.h"
#include "sensors.h"
#include "navigation.h"
#include "battery.h"
#include "wifi_manager.h"
#include "mqtt_client.h"
#include "cleaning.h"

static bool autoStartPending = AUTO_START_ON_BOOT;

// Che do tu chay khi bat nguon / sau reset
static void startDefaultMode() {
  if (BOOT_MODE_DOCK) navStartDock();
  else                navStartAuto();
}

static void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'g': case 'G': autoStartPending = false; navStartAuto(); break;
      case 'h': case 'H': autoStartPending = false; navStartDock(); break;
      case 'x': case 'X': autoStartPending = false; navStop();      break;
      case 'w': case 'W': navManual(MANUAL_FORWARD);  break;
      case 's': case 'S': navManual(MANUAL_BACKWARD); break;
      case 'a': case 'A': navManual(MANUAL_LEFT);     break;
      case 'd': case 'D': navManual(MANUAL_RIGHT);    break;
      default: break;
    }
  }
}

// Lenh tu backend ghi de lenh tu chay luc khoi dong (giong khi go lenh qua Serial)
static void onRemoteCommand() {
  autoStartPending = false;
}

// Dang chay AUTO ma pin yeu -> bao canh bao, ket thuc task, tu ve dock
static void checkLowBattery() {
  if (navGetMode() != MODE_AUTO || !batteryLow()) return;
  mqttAlert("Pin yếu", "Pin robot sắp hết, robot đang quay về trạm sạc.");
  mqttFinishTask();
  navStartDock();
}

void setup() {
  Serial.begin(SERIAL_BAUD);

  cleaningInit();   // som nhat co the: dat relay ve TAT ngay sau khi khoi dong
  motorInit();
  sensorsInit();
  navInit();
  batteryInit();
  wifiInit();
  mqttInit(onRemoteCommand);
}

void loop() {
  handleSerial();

  if (autoStartPending && millis() >= AUTO_START_DELAY_MS) {
    autoStartPending = false;
    startDefaultMode();
  }

  sensorsUpdate();
  batteryUpdate();
  checkLowBattery();
  navUpdate();
  cleaningUpdate();
  motorUpdate();
  wifiUpdate();
  mqttUpdate();
}
