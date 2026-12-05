#pragma once
#include <Arduino.h>

void motorInit();

// Dat toc do cho 2 banh (-255..255). Ap dung o lan motorUpdate() ke tiep.
void motorSet(int left, int right);

// Ngat dien motor ve 0 (tha troi)
void motorStop();

// Dung ngay lap tuc (phanh chu dong) - dung khi gap vat can
void motorBrake();

// Goi lien tuc trong loop(): xuat PWM ra L298N (va tat kick sau MOTOR_KICK_MS)
void motorUpdate();
