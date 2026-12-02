#pragma once

// ============================================================
//  CHAN KET NOI
// ============================================================

// --- L298N ---
// Motor A (ENA/IN1/IN2) = banh TRAI, Motor B (ENB/IN3/IN4) = banh PHAI
#define PIN_ENA 13
#define PIN_IN1 12
#define PIN_IN2 14
#define PIN_IN3 27
#define PIN_IN4 26
#define PIN_ENB 25

// --- HC-SR04 ---
// Luu y: GPIO34/35/36/39 chi la chan INPUT, khong dung lam Trig duoc.
// Vi vay cam bien PHAI dung D21 (Trig) / D19 (Echo).
#define PIN_TRIG_CENTER 33
#define PIN_ECHO_CENTER 32
#define PIN_TRIG_RIGHT  21
#define PIN_ECHO_RIGHT  19
#define PIN_TRIG_LEFT   23
#define PIN_ECHO_LEFT   22

// --- TCRT5000 (chong roi) ---
// Gan duoi day, phia truoc, mat cam bien huong xuong san cach ~5-10 mm.
// Chi dung D0 = ngo ra so cua LM393 (do nhay chinh bang bien tro tren module).
// Chan A0 cua module de trong, khong noi.
#define PIN_CLIFF_DO 4

// --- Module cam bien dien ap (cau chia 30k/7.5k) ---
// VCC/GND (cau vit) -> +/- pin 3S, chan S -> GPIO34, chan "-" -> GND ESP32.
// GPIO34 thuoc ADC1 nen van doc duoc khi bat WiFi.
#define PIN_BATT_SENSE 34

// --- Relay quat hut + 2 choi quet (nguon 12V tu pin 3S qua cau chi) ---
// IN cua relay -> D17. VCC/GND relay -> nguon module + GND chung voi ESP32.
#define PIN_CLEANING_RELAY 17

// --- Mat thu hong ngoai VS1838B (tim duong ve dock) ---
// OUT -> D16, VCC -> 3.3V, GND -> GND. Ngo ra muc THAP khi nhan duoc IR dieu che 38 kHz.
#define PIN_IR_DOCK 16

// ============================================================
//  DONG CO
// ============================================================

#define MOTOR_PWM_FREQ 1000   // Hz - L298N chay tot o tan so thap
#define MOTOR_PWM_RES  8      // bit -> duty 0..255

// Dao chieu neu banh quay nguoc so voi mong muon (do dau day)
#define MOTOR_LEFT_INVERT  false
#define MOTOR_RIGHT_INVERT false

// Bu lech toc do 2 banh de robot di thang (0.0 .. 1.0)
#define MOTOR_LEFT_TRIM  1.00f
#define MOTOR_RIGHT_TRIM 1.00f

// PWM toi thieu de motor bat dau quay (vung chet). Can chinh theo motor thuc te.
#define MOTOR_MIN_PWM  50
// "Moi" motor khi khoi dong tu dung yen / doi chieu
#define MOTOR_KICK_PWM 150
#define MOTOR_KICK_MS  100

// Tang/giam toc tu tu: moi MOTOR_RAMP_INTERVAL_MS thay doi MOTOR_RAMP_STEP
#define MOTOR_RAMP_INTERVAL_MS 10
#define MOTOR_RAMP_STEP        3

// ============================================================
//  TOC DO (0..255) - chay cham de hut bui
// ============================================================

// Neu motor khong quay noi -> tang MOTOR_MIN_PWM; muon cham hon -> giam SPEED_CRUISE
// (gia tri nho hon MOTOR_MIN_PWM se tu dong duoc nang len MOTOR_MIN_PWM)
#define SPEED_CRUISE   58   // chay thang binh thuong (cham de hut bui)
#define SPEED_SLOW     50   // khi phia truoc co vat can o gan
// Lui/quay chi dien ra ngan khi tranh vat can -> can luc manh hon di thang
// (quay tai cho banh bi truot ngang nen ton luc nhat)
#define SPEED_TURN     60   // quay tai cho
#define SPEED_BACK     50   // lui
#define SPEED_MANUAL   58   // dieu khien tay

#define STEER_FACTOR  0.85f // banh phia trong khi lach tranh tuong

// Dieu khien tay tu xa (app nhan giu D-pad): app gui lai lenh MOVE moi ~250 ms.
// Qua thoi gian nay khong nhan duoc MOVE moi -> tu dung (mat mang, app bi tat, tha nut...).
// Lenh tay qua Serial (w/a/s/d) khong bi gioi han thoi gian.
#define MANUAL_REMOTE_TIMEOUT_MS 800

// ============================================================
//  QUAT HUT + CHOI QUET (relay)
// ============================================================

// Muc logic tai IN lam relay DONG. Phan lon module relay 1 kenh co opto kich muc THAP (LOW);
// module co jumper H/L thi theo vi tri jumper. Neu relay bat khi robot dung -> doi gia tri nay.
#define CLEANING_RELAY_ACTIVE_LEVEL HIGH
// Cong tac tong: false = relay LUON TAT o moi che do (de test di chuyen / ve dock)
#define CLEANING_ENABLED     false
// true: dieu khien tay (MANUAL) cung bat quat + choi; false: chi bat khi chay AUTO
#define CLEANING_IN_MANUAL   true
// Bat relay sau khi robot bat dau chay bay nhieu ms (khong de dong khoi dong cung luc voi banh xe)
#define CLEANING_ON_DELAY_MS 500
// Sau khi tat, phai cho it nhat bay nhieu ms moi bat lai (bao ve tiep diem relay)
#define CLEANING_MIN_OFF_MS  1500

// ============================================================
//  CAM BIEN SIEU AM
// ============================================================

#define SONAR_INTERVAL_MS 30      // khoang cach giua 2 lan do (tranh nhieu cheo)
#define SONAR_TIMEOUT_US  15000   // ~2.5 m
#define SONAR_MAX_CM      250.0f  // khong co echo -> coi nhu thoang
#define SONAR_MIN_CM      2.0f

// ============================================================
//  CAM BIEN CHONG ROI (TCRT5000)
// ============================================================

// Module thuong: thay san (co phan xa) -> D0 = LOW, den bao sang
//                mat san (mep cau thang) -> D0 = HIGH
// Neu module cua ban nguoc lai thi doi thanh LOW.
#define CLIFF_DO_ACTIVE_LEVEL HIGH

// So lan doc lien tiep phai bao "mat san" moi coi la nguy co roi (loc nhieu)
#define CLIFF_CONFIRM_SAMPLES 3
// Phai thay lai san lien tuc trong thoi gian nay moi xoa canh bao
#define CLIFF_RELEASE_MS      150

// Sau khi thay lai san, lui them doan nay de banh xe cach xa mep
#define CLIFF_EXTRA_BACKUP_MS 300
// Sau mep roi quay co dinh thoi gian nay (~90 do, can chinh theo robot; ESCAPE_TURN_MS ~180 do).
// Khong dung sieu am de quyet dinh vi sieu am khong nhin thay mep roi.
#define CLIFF_TURN_MS         750

// ============================================================
//  PIN 3S (Li-ion / LiPo)
// ============================================================

#define BATT_CELLS          3
#define BATT_DIVIDER_RATIO  5.0f    // (30k + 7.5k) / 7.5k
// He so hieu chinh: do pin bang dong ho, BATT_CALIB = V_dong_ho / V_hien_thi
#define BATT_CALIB          1.00f
#define BATT_SAMPLES        16      // so mau ADC lay trung binh moi lan doc
#define BATT_INTERVAL_MS    200
#define BATT_FILTER_ALPHA   0.1f    // 0..1, nho hon = muot hon nhung cham hon
#define BATT_LOW_PERCENT    15      // dang AUTO ma pin duoi muc nay -> tu ve dock

// ============================================================
//  NGUONG TRANH VAT CAN (cm)
// ============================================================

#define DIST_STOP_CENTER   15   // phia truoc < nguong nay -> dung, lui, quay
#define DIST_SLOW_CENTER   35   // phia truoc < nguong nay -> giam toc
#define DIST_CLEAR_CENTER  30   // dang quay, phia truoc > nguong nay -> di tiep
#define DIST_STOP_SIDE     10   // ben canh qua sat -> xu ly nhu vat can
#define DIST_STEER_SIDE    18   // ben canh gan -> lach nhe ra xa
#define DIST_SIDE_EQUAL    10   // trai/phai chenh nhau it hon -> giu huong quay cu

// ============================================================
//  THOI GIAN XU LY VAT CAN (ms)
// ============================================================

#define BRAKE_MS        150
#define BACKUP_MS       500
#define TURN_MIN_MS     400
#define TURN_MAX_MS     2000
#define ESCAPE_TURN_MS  1500   // ~180 do, can chinh theo robot

// --- Phu kin nha (che do AUTO) ---
// Gap vat can -> quay NGAU NHIEN tu TURN_MIN_MS den AUTO_TURN_RANDOM_MAX_MS (va phia truoc phai thoang)
// -> moi lan bat tuong 1 goc khac nhau, lau dan se phu het phong. Phai <= TURN_MAX_MS.
#define AUTO_TURN_RANDOM_MAX_MS  1500   // ~180 do (= ESCAPE_TURN_MS)
// Di thang lien tuc qua lau khong gap gi (phong trong) -> tu re ngau nhien. 0 = tat
#define AUTO_STRAIGHT_MAX_MS     8000

// Gap vat can STUCK_COUNT lan trong STUCK_WINDOW_MS -> coi nhu ket goc
#define STUCK_COUNT      4
#define STUCK_WINDOW_MS  6000

// ============================================================
//  VE DOCK (theo den hong ngoai cua dock)
// ============================================================
// Dock co 2 LED IR nhap nhay LUAN PHIEN (xem dock_ir_beacon.ino):
//   LED XA  (manh): cum ngan ~600 us  -> robot thay tu xa, di theo huong dock
//   LED GAN (yeu) : cum dai ~1500 us -> chi thay khi sat dock -> vat can phia truoc LA DOCK
// Thay LED GAN + gap vat can -> dung lai (khong ne).
// Nen boc mat thu bang ong (ong hut / vo but den) huong ra truoc de robot chi thay dock khi nhin thang.

// Moi cua so DOCK_IR_WINDOW_MS phai co it nhat DOCK_IR_MIN_EDGES cum thi coi la thay LED (loc nhieu)
#define DOCK_IR_WINDOW_MS   100
#define DOCK_IR_MIN_EDGES   3
// Mat tin hieu lau hon thoi gian nay moi coi la mat
#define DOCK_IR_HOLD_MS     300

// Tim dock: quay tai cho LIEN TUC voi toc do nay (cham hon SPEED_TURN de khong quay lo dock).
// Robot khong quay noi -> tang len; quay nhanh qua, hay quay lo dock -> giam (toi thieu = MOTOR_MIN_PWM)
#define SPEED_SEARCH          55
// Tim qua lau khong thay -> dung han (0 = tim mai mai)
#define DOCK_SEARCH_TIMEOUT_MS 60000
// Sau khi ne vat can, di thang them bay nhieu ms (du mat tin hieu) de vuot qua vat can roi moi tim lai
#define DOCK_AFTER_AVOID_MS   1000
// Bat quat hut + choi khi dang ve dock
#define CLEANING_IN_DOCK      false

// ============================================================
//  WIFI / MQTT (backend) - SSID/mat khau WiFi nam trong secrets.h
// ============================================================

#define WIFI_RETRY_MS        10000

#define MQTT_BROKER_IP       "10.1.0.223"
#define MQTT_BROKER_PORT     1883
#define MQTT_ROBOT_ID        3                  // phai trung id robot trong database backend
#define MQTT_TOPIC_PREFIX    "robot-vacuum/v1"  // = app.mqtt.topic-prefix cua backend
#define MQTT_RETRY_MS        5000
// Mo TCP toi broker toi da bao lau (loop() bi chan trong luc nay -> de ngan)
#define MQTT_CONNECT_TIMEOUT_MS 500
#define MQTT_KEEPALIVE_S     15
// Backend coi telemetry cu hon 30 s la mat ket noi
#define MQTT_TELEMETRY_INTERVAL_MS 2000

// Telemetry can gio UTC that (sentAt). Khong co Internet -> dat NTP server trong LAN.
// Chua dong bo duoc NTP thi lay gio tu issuedAt cua lenh dau tien backend gui xuong.
#define NTP_SERVER_1         "pool.ntp.org"
#define NTP_SERVER_2         "time.google.com"

// ============================================================
//  KHAC
// ============================================================

#define SERIAL_BAUD        115200
#define DEBUG_INTERVAL_MS  500
#define AUTO_START_ON_BOOT true    // true: tu chay sau khi bat nguon
// Che do tu chay khi bat nguon: true = VE DOCK (de test), false = AUTO (hut bui)
#define BOOT_MODE_DOCK     true
#define AUTO_START_DELAY_MS 3000
