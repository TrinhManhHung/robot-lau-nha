#include "sensors.h"
#include "config.h"

namespace {

enum SonarId : uint8_t { SONAR_LEFT, SONAR_CENTER, SONAR_RIGHT, SONAR_COUNT };

struct Sonar {
  uint8_t trig, echo;
  float hist[3];
  uint8_t idx;
};

Sonar sonars[SONAR_COUNT] = {
  {PIN_TRIG_LEFT,   PIN_ECHO_LEFT,   {SONAR_MAX_CM, SONAR_MAX_CM, SONAR_MAX_CM}, 0},
  {PIN_TRIG_CENTER, PIN_ECHO_CENTER, {SONAR_MAX_CM, SONAR_MAX_CM, SONAR_MAX_CM}, 0},
  {PIN_TRIG_RIGHT,  PIN_ECHO_RIGHT,  {SONAR_MAX_CM, SONAR_MAX_CM, SONAR_MAX_CM}, 0},
};

// Cam bien giua duoc do gap doi vi quan trong nhat khi di thang
const SonarId ORDER[] = {SONAR_CENTER, SONAR_LEFT, SONAR_CENTER, SONAR_RIGHT};
const uint8_t ORDER_LEN = sizeof(ORDER) / sizeof(ORDER[0]);

uint8_t orderIdx = 0;
uint32_t lastMeasureMs = 0;
Distances data = {SONAR_MAX_CM, SONAR_MAX_CM, SONAR_MAX_CM};

CliffState cliff = {false, false};
uint8_t cliffHits = 0;
uint32_t cliffLastActiveMs = 0;

// --- IR dock (VS1838B) ---
// OUT keo LOW khi bat dau 1 cum 38 kHz. Do khoang cach giua 2 lan bat dau cum de biet LED nao:
//   cu 1200 us 1 cum = LED XA, cu 3000 us 1 cum = LED GAN.
// (Khong do do dai cum vi tin hieu yeu lam cum ngan lai -> doan nham LED.)
volatile uint32_t irLastFallUs = 0;
volatile uint32_t irFarPulses = 0;
volatile uint32_t irNearPulses = 0;

uint32_t irWindowStartMs = 0;
uint32_t irFarLastMs = 0, irNearLastMs = 0;
bool irFar = false, irNear = false;
bool irFarLogged = false, irNearLogged = false;

void ARDUINO_ISR_ATTR onIrFall() {
  uint32_t now = micros();
  uint32_t period = now - irLastFallUs;   // tu dau cum truoc toi dau cum nay
  irLastFallUs = now;
  if (period >= 800 && period < 2000)       irFarPulses++;   // ~1200 us
  else if (period >= 2000 && period < 4500) irNearPulses++;  // ~3000 us
}

void updateDockIr(uint32_t now) {
  // Moi cua so: du DOCK_IR_MIN_EDGES cum thi coi la thay LED do (loc nhieu)
  if (now - irWindowStartMs >= DOCK_IR_WINDOW_MS) {
    irWindowStartMs = now;
    noInterrupts();
    uint32_t far = irFarPulses, near = irNearPulses;
    irFarPulses = irNearPulses = 0;
    interrupts();
    if (far  >= DOCK_IR_MIN_EDGES) irFarLastMs  = now ? now : 1;
    if (near >= DOCK_IR_MIN_EDGES) irNearLastMs = now ? now : 1;
  }
  irFar  = irFarLastMs  != 0 && now - irFarLastMs  < DOCK_IR_HOLD_MS;
  irNear = irNearLastMs != 0 && now - irNearLastMs < DOCK_IR_HOLD_MS;

  if (irFar != irFarLogged) {
    irFarLogged = irFar;
    Serial.println(irFar ? "[SENSOR] Thay LED XA cua dock" : "[SENSOR] Mat LED XA cua dock");
  }
  if (irNear != irNearLogged) {
    irNearLogged = irNear;
    Serial.println(irNear ? "[SENSOR] Thay LED GAN cua dock (dock o sat phia truoc)"
                          : "[SENSOR] Mat LED GAN cua dock");
  }
}

// Doc moi vong loop (khong gioi han tan suat) vi nguy co roi can phan ung nhanh nhat
void updateCliff(uint32_t now) {
  cliff.raw = digitalRead(PIN_CLIFF_DO) == CLIFF_DO_ACTIVE_LEVEL;

  if (cliff.raw) {
    cliffLastActiveMs = now;
    if (cliffHits < CLIFF_CONFIRM_SAMPLES) cliffHits++;
    if (cliffHits >= CLIFF_CONFIRM_SAMPLES && !cliff.detected) {
      cliff.detected = true;
      Serial.println("[SENSOR] NGUY CO ROI!");
    }
  } else {
    cliffHits = 0;
    if (cliff.detected && now - cliffLastActiveMs >= CLIFF_RELEASE_MS) {
      cliff.detected = false;
      Serial.println("[SENSOR] Da thay lai san");
    }
  }
}

float measureCm(const Sonar& s) {
  digitalWrite(s.trig, LOW);
  delayMicroseconds(2);
  digitalWrite(s.trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(s.trig, LOW);

  unsigned long us = pulseIn(s.echo, HIGH, SONAR_TIMEOUT_US);
  if (us == 0) return SONAR_MAX_CM;

  float cm = us / 58.0f;
  return constrain(cm, SONAR_MIN_CM, SONAR_MAX_CM);
}

float median3(float a, float b, float c) {
  if (a > b) { float t = a; a = b; b = t; }
  if (b > c) { float t = b; b = c; c = t; }
  if (a > b) { float t = a; a = b; b = t; }
  return b;
}

}  // namespace

void sensorsInit() {
  for (Sonar& s : sonars) {
    pinMode(s.trig, OUTPUT);
    digitalWrite(s.trig, LOW);
    pinMode(s.echo, INPUT);
  }

  // Module da co dien tro keo len tren D0
  pinMode(PIN_CLIFF_DO, INPUT);

  // VS1838B co ngo ra open-collector + tro keo len noi; them keo len trong cho chac
  pinMode(PIN_IR_DOCK, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_IR_DOCK), onIrFall, FALLING);
}

void sensorsUpdate() {
  uint32_t now = millis();
  updateCliff(now);
  updateDockIr(now);

  if (now - lastMeasureMs < SONAR_INTERVAL_MS) return;
  lastMeasureMs = now;

  SonarId id = ORDER[orderIdx];
  orderIdx = (orderIdx + 1) % ORDER_LEN;

  Sonar& s = sonars[id];
  s.hist[s.idx] = measureCm(s);
  s.idx = (s.idx + 1) % 3;
  float filtered = median3(s.hist[0], s.hist[1], s.hist[2]);

  switch (id) {
    case SONAR_LEFT:   data.left = filtered;   break;
    case SONAR_CENTER: data.center = filtered; break;
    case SONAR_RIGHT:  data.right = filtered;  break;
    default: break;
  }
}

const Distances& sensorsGet() {
  return data;
}

const CliffState& sensorsCliff() {
  return cliff;
}

bool sensorsDockIr() {
  return irFar || irNear;
}

bool sensorsDockNear() {
  return irNear;
}
