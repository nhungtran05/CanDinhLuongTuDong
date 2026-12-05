#include "actuators.h"

void ActuatorsModule::begin() {
  // Cau hinh chan dieu khien BTS7960
  pinMode(PIN_BTS_RPWM, OUTPUT);
  pinMode(PIN_BTS_LPWM, OUTPUT);
  pinMode(PIN_BTS_EN, OUTPUT);
  beltStop();

  // Cau hinh den bao loi
  pinMode(PIN_LED_ERR, OUTPUT);
  setErrorAlarm(false);

  // Dong kin van ngay khi khoi dong de tranh ro vat lieu
  _gateServo.attach(PIN_SERVO_GATE);
  gateClose();
}

void ActuatorsModule::beltForward(uint8_t pwm) {
  analogWrite(PIN_BTS_LPWM, 0);
  analogWrite(PIN_BTS_RPWM, pwm);
  digitalWrite(PIN_BTS_EN, HIGH); // Cho phep cau H BTS7960 hoat dong
}

void ActuatorsModule::beltReverse(uint8_t pwm) {
  analogWrite(PIN_BTS_RPWM, 0);
  analogWrite(PIN_BTS_LPWM, pwm);
  digitalWrite(PIN_BTS_EN, HIGH);
}

void ActuatorsModule::beltStop() {
  analogWrite(PIN_BTS_RPWM, 0);
  analogWrite(PIN_BTS_LPWM, 0);
  digitalWrite(PIN_BTS_EN, LOW);  // Khoa ngo ra cau H, tiet kiem nang luong
}

void ActuatorsModule::setGateAngle(int angle) {
  if (_currentGateAngle != angle) {
    _gateServo.write(angle);
    _currentGateAngle = angle;
  }
}

void ActuatorsModule::gateClose() {
  setGateAngle(SERVO_ANG_CLOSE);
}

void ActuatorsModule::gateSlow() {
  setGateAngle(SERVO_ANG_SLOW);
}

void ActuatorsModule::gateFast() {
  setGateAngle(SERVO_ANG_FAST);
}

void ActuatorsModule::setErrorAlarm(bool active) {
  digitalWrite(PIN_LED_ERR, active ? HIGH : LOW);
}
