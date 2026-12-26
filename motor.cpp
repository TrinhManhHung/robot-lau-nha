
#include <Arduino.h>
#include <esp_arduino_version.h>

#include "motor.h"
#include "config.h"

namespace {

// =====================================================
// 1. Cau truc luu trang thai cua moi banh xe
// =====================================================

struct Wheel {
  uint8_t in1, in2, en, ch;

  int speed;                 // Toc do dang xuat len phan cung (-255..255)
  int targetSpeed;           // Toc do mong muon moi nhat tu motorSet()

  int8_t lastDir;            // Chieu quay gan nhat: -1, 0, +1
  uint32_t lastMoveMs;       // Thoi diem gan nhat phan mem cap lenh quay

  uint32_t brakeUntil;       // Thoi diem ket thuc phanh dao chieu
  uint32_t kickUntil;        // Thoi diem ket thuc xung kick khoi dong
};

// Banh trai: kenh PWM 0
Wheel wheelL = {
  PIN_IN1, PIN_IN2, PIN_ENA, 0,
  0, 0, 0, 0, 0, 0
};

// Banh phai: kenh PWM 1
Wheel wheelR = {
  PIN_IN3, PIN_IN4, PIN_ENB, 1,
  0, 0, 0, 0, 0, 0
};

// Phanh chu dong cho ca hai banh
bool braking = false;


// =====================================================
// 2. Cau hinh va xuat PWM
// =====================================================

// Ho tro ESP32 Arduino Core 2.x va 3.x
void pwmAttach(const Wheel& w) {

#if ESP_ARDUINO_VERSION_MAJOR >= 3

  // Core 3.x: gan PWM truc tiep vao chan GPIO
  ledcAttach(w.en, MOTOR_PWM_FREQ, MOTOR_PWM_RES);

#else

  // Core 2.x: cau hinh PWM theo kenh LEDC
  ledcSetup(w.ch, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
  ledcAttachPin(w.en, w.ch);

#endif
}

void pwmWrite(const Wheel& w, uint32_t duty) {

  duty = constrain(duty, 0, 255);

#if ESP_ARDUINO_VERSION_MAJOR >= 3

  // Core 3.x: ledcWrite nhan chan GPIO
  ledcWrite(w.en, duty);

#else

  // Core 2.x: ledcWrite nhan kenh PWM
  ledcWrite(w.ch, duty);

#endif
}


// =====================================================
// 3. Xac dinh chieu quay
// =====================================================

int8_t signOf(int v) {
  return (v > 0) ? 1 : (v < 0 ? -1 : 0);
}


// =====================================================
// 4. Xu ly lenh dieu khien mot banh
// =====================================================

void setWheel(Wheel& w, int speed, uint32_t now) {

  // Gioi han toc do trong khoang -255 den 255
  speed = constrain(speed, -255, 255);

  // Luu lenh moi nhat
  w.targetSpeed = speed;


  // Neu dang trong thoi gian phanh dao chieu
  // Chi cap nhat targetSpeed, khong reset timer
  if (w.brakeUntil != 0 &&
      (int32_t)(now - w.brakeUntil) < 0) {

    w.speed = 0;
    return;
  }

  // Da het thoi gian phanh
  w.brakeUntil = 0;


  // Xac dinh chieu quay moi
  int8_t newDir = signOf(speed);


  // Kiem tra co can phanh truoc khi dao chieu khong
  bool recentlyOpposite =
      (newDir != 0 &&
       w.lastDir != 0 &&
       newDir != w.lastDir) &&
      (w.speed != 0 ||
       (now - w.lastMoveMs < MOTOR_REVERSE_BRAKE_MS));


  if (recentlyOpposite) {

    // Ghi nhan thoi diem phat hien dao chieu
    if (w.speed != 0) {
      w.lastMoveMs = now;
    }

    // Dua toc do dau ra ve 0
    w.speed = 0;

    // Bat dau thoi gian phanh dao chieu
    w.brakeUntil = now + MOTOR_REVERSE_BRAKE_MS;

    return;
  }


  // Kick khi bat dau quay tu trang thai dung
  if (speed != 0 && w.speed == 0) {
    w.kickUntil = now + MOTOR_KICK_MS;
  }


  // Cap nhat thoi diem gan nhat co lenh quay
  if (w.speed != 0) {
    w.lastMoveMs = now;
  }


  // Cap nhat toc do dau ra
  w.speed = speed;


  // Cap nhat chieu quay gan nhat
  if (newDir != 0) {
    w.lastDir = newDir;
    w.lastMoveMs = now;
  }
}


// =====================================================
// 5. Cap nhat trang thai banh xe
// =====================================================

void updateWheelState(Wheel& w, uint32_t now) {

  // Kiem tra da het thoi gian phanh dao chieu chua
  if (w.brakeUntil != 0 &&
      (int32_t)(now - w.brakeUntil) >= 0) {

    // Ket thuc phanh dao chieu
    w.brakeUntil = 0;

    // Xoa chieu quay cu
    w.lastDir = 0;


    // Neu van con lenh di chuyen moi
    if (w.targetSpeed != 0) {

      // Bat dau kick cho chieu quay moi
      w.kickUntil = now + MOTOR_KICK_MS;

      // Luu chieu quay moi
      w.lastDir = signOf(w.targetSpeed);

      // Cap nhat thoi diem bat dau cap lenh quay
      w.lastMoveMs = now;
    }

    // Cho phep chay theo lenh moi nhat
    w.speed = w.targetSpeed;
  }

  // Neu banh dang duoc cap lenh quay
  else if (w.speed != 0) {

    w.lastMoveMs = now;
  }

  // Neu banh da dung du lau
  else if (w.lastDir != 0 &&
           (now - w.lastMoveMs >= MOTOR_REVERSE_BRAKE_MS)) {

    // Xoa chieu cu de lan chay tiep theo khong bi tre
    w.lastDir = 0;
  }
}


// =====================================================
// 6. Xuat tin hieu dieu khien ra L298N
// =====================================================

void applyOutput(const Wheel& w, uint32_t now) {

  // Truong hop motor dang dung
  if (w.speed == 0) {

    // Phanh chu dong neu dang co yeu cau phanh
    // hoac dang trong thoi gian cho dao chieu
    if (braking || w.brakeUntil != 0) {

      // IN1 = IN2 = HIGH, EN = HIGH
      // Dua L298N vao trang thai phanh
      digitalWrite(w.in1, HIGH);
      digitalWrite(w.in2, HIGH);

      pwmWrite(w, 255);
    }

    // Khong phanh chu dong -> tha troi
    else {

      digitalWrite(w.in1, LOW);
      digitalWrite(w.in2, LOW);

      pwmWrite(w, 0);
    }

    return;
  }


  // Truong hop motor quay tien
  if (w.speed > 0) {

    digitalWrite(w.in1, HIGH);
    digitalWrite(w.in2, LOW);
  }

  // Truong hop motor quay lui
  else {

    digitalWrite(w.in1, LOW);
    digitalWrite(w.in2, HIGH);
  }


  // Tinh PWM theo toc do yeu cau
  int duty = max(abs(w.speed), MOTOR_MIN_PWM);


  // Tang PWM trong thoi gian kick khoi dong
  if ((int32_t)(now - w.kickUntil) < 0) {
    duty = max(duty, MOTOR_KICK_PWM);
  }


  // Xuat PWM ra chan EN
  pwmWrite(w, constrain(duty, 0, 255));
}

}  // namespace


// =====================================================
// 7. Khoi tao motor
// =====================================================

void motorInit() {

  for (Wheel* w : {&wheelL, &wheelR}) {

    pinMode(w->in1, OUTPUT);
    pinMode(w->in2, OUTPUT);

    digitalWrite(w->in1, LOW);
    digitalWrite(w->in2, LOW);

    // Khoi tao PWM
    pwmAttach(*w);

    // Ban dau khong cap PWM
    pwmWrite(*w, 0);
  }

  braking = false;
}


// =====================================================
// 8. Dat toc do cho hai banh
// =====================================================

void motorSet(int left, int right) {

  uint32_t now = millis();

  // Huy yeu cau phanh chung
  // Neu dang cho dao chieu, brakeUntil van giu trang thai phanh
  braking = false;

  // Xu ly rieng tung banh
  setWheel(wheelL, left, now);
  setWheel(wheelR, right, now);
}


// =====================================================
// 9. Dung motor - tha troi
// =====================================================

void motorStop() {

  motorSet(0, 0);
}


// =====================================================
// 10. Phanh chu dong ca hai banh
// =====================================================

void motorBrake() {

  braking = true;

  uint32_t now = millis();

  for (Wheel* w : {&wheelL, &wheelR}) {

    // Neu banh dang co lenh quay,
    // luu thoi diem bat dau dung
    if (w->speed != 0) {
      w->lastMoveMs = now;
    }

    // Dung dau ra va xoa lenh di chuyen
    w->speed = 0;
    w->targetSpeed = 0;

    // Huy bo dem phanh dao chieu cu
    w->brakeUntil = 0;

    // Xuat tin hieu phanh ngay lap tuc
    applyOutput(*w, now);
  }
}


// =====================================================
// 11. Cap nhat motor lien tuc trong loop()
// =====================================================

void motorUpdate() {

  uint32_t now = millis();

  // Cap nhat trang thai phanh va dao chieu
  updateWheelState(wheelL, now);
  updateWheelState(wheelR, now);

  // Xuat tin hieu dieu khien ra hai banh
  applyOutput(wheelL, now);
  applyOutput(wheelR, now);
}
