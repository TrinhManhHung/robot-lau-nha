#include "motor.h"
#include "config.h"

namespace {

struct Wheel {
  uint8_t in1, in2, en, ch;
  int speed;
  uint32_t kickUntil;
};

Wheel wheelL = {PIN_IN1, PIN_IN2, PIN_ENA, 0, 0, 0};
Wheel wheelR = {PIN_IN3, PIN_IN4, PIN_ENB, 1, 0, 0};

bool braking = false;

// ESP32 Arduino core 2.x: PWM theo kenh LEDC
void pwmAttach(const Wheel& w) {
  ledcSetup(w.ch, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
  ledcAttachPin(w.en, w.ch);
}

void pwmWrite(const Wheel& w, uint32_t duty) {
  ledcWrite(w.ch, duty);
}

void setWheel(Wheel& w, int speed, uint32_t now) {
  speed = constrain(speed, -255, 255);
  // Bat dau quay tu dung yen hoac doi chieu -> kick de thang ma sat tinh
  if (speed != 0 && (w.speed == 0 || (w.speed > 0) != (speed > 0))) {
    w.kickUntil = now + MOTOR_KICK_MS;
  }
  w.speed = speed;
}

void applyOutput(const Wheel& w, uint32_t now) {
  if (w.speed == 0) {
    if (braking) {
      // IN1 = IN2 = HIGH, EN = HIGH -> phanh nhanh
      digitalWrite(w.in1, HIGH);
      digitalWrite(w.in2, HIGH);
      pwmWrite(w, 255);
    } else {
      digitalWrite(w.in1, LOW);
      digitalWrite(w.in2, LOW);
      pwmWrite(w, 0);
    }
    return;
  }

  digitalWrite(w.in1, w.speed > 0 ? HIGH : LOW);
  digitalWrite(w.in2, w.speed > 0 ? LOW : HIGH);

  int duty = max(abs(w.speed), MOTOR_MIN_PWM);
  if (now < w.kickUntil) duty = max(duty, MOTOR_KICK_PWM);
  pwmWrite(w, constrain(duty, 0, 255));
}

}  // namespace

void motorInit() {
  for (Wheel* w : {&wheelL, &wheelR}) {
    pinMode(w->in1, OUTPUT);
    pinMode(w->in2, OUTPUT);
    digitalWrite(w->in1, LOW);
    digitalWrite(w->in2, LOW);
    pwmAttach(*w);
    pwmWrite(*w, 0);
  }
}

void motorSet(int left, int right) {
  uint32_t now = millis();
  braking = false;
  setWheel(wheelL, left, now);
  setWheel(wheelR, right, now);
}

void motorStop() {
  motorSet(0, 0);
}

void motorBrake() {
  braking = true;
  uint32_t now = millis();
  for (Wheel* w : {&wheelL, &wheelR}) {
    w->speed = 0;
    applyOutput(*w, now);
  }
}

void motorUpdate() {
  uint32_t now = millis();
  applyOutput(wheelL, now);
  applyOutput(wheelR, now);
}
