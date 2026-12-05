#pragma once
#include <Arduino.h>
#include <Servo.h>
#include "config.h"

class ActuatorsModule {
public:
  void begin();

  // Dieu khien dong co bang tai qua driver BTS7960
  void beltForward(uint8_t pwm = BELT_PWM_RUN);
  void beltReverse(uint8_t pwm = BELT_PWM_JAM);
  void beltStop();

  // Dieu khien van gat pheu qua Servo MG996R
  void gateClose();
  void gateSlow();
  void gateFast();

  // Den / coi bao loi
  void setErrorAlarm(bool active);

private:
  Servo _gateServo;
  int _currentGateAngle = -1;
  void setGateAngle(int angle);
};
