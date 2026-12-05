#include "scale.h"

void ScaleModule::begin(float initialScaleFactor) {
  _scaleFactor = (initialScaleFactor > 1.0f) ? initialScaleFactor : 420.0f;
  _hx.begin(PIN_HX711_DT, PIN_HX711_SCK);
  _hx.set_gain(128); // Kenh A, do loi 128 (dai vi sai +/- 20 mV)
  resetFilter();
}

long ScaleModule::median3(long a, long b, long c) const {
  if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
  if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
  return c;
}

void ScaleModule::setFilterWindow(uint8_t winSize) {
  if (winSize < 1) winSize = 1;
  if (winSize > FILTER_WIN_MAX) winSize = FILTER_WIN_MAX;
  if (_winSize != winSize) {
    _winSize = winSize;
    resetFilter();
  }
}

void ScaleModule::resetFilter() {
  _medIdx = 0;
  _medCount = 0;
  _avgIdx = 0;
  _validSamples = 0;
  for (uint8_t i = 0; i < FILTER_WIN_MAX; ++i) {
    _avgBuf[i] = _filteredRaw;
  }
}

void ScaleModule::update() {
  if (!_hx.is_ready()) return;

  long raw = _hx.read();

  // Tang 1: Loc trung vi 3 mau loai bo xung nhieu dot bien
  _medBuf[_medIdx] = raw;
  _medIdx = (_medIdx + 1) % 3;
  if (_medCount < 3) _medCount++;

  long medVal = (_medCount == 3) ? median3(_medBuf[0], _medBuf[1], _medBuf[2]) : raw;

  // Tang 2: Loc trung binh truot tren cua so _winSize mau
  _avgBuf[_avgIdx] = medVal;
  _avgIdx = (_avgIdx + 1) % _winSize;
  if (_validSamples < _winSize) _validSamples++;

  int64_t sum = 0;
  for (uint8_t i = 0; i < _validSamples; ++i) {
    sum += _avgBuf[i];
  }
  _filteredRaw = static_cast<long>(sum / _validSamples);
}

void ScaleModule::tareSystemZero() {
  // Doc trung binh 24 mau khi be can trong
  int64_t sum = 0;
  uint8_t collected = 0;
  unsigned long tStart = millis();
  while (collected < 24 && (millis() - tStart < 1000)) {
    if (_hx.is_ready()) {
      sum += _hx.read();
      collected++;
    }
  }
  if (collected > 0) {
    _systemZeroRaw = static_cast<long>(sum / collected);
    _boxTareRaw = _systemZeroRaw;
    _filteredRaw = _systemZeroRaw;
    resetFilter();
  }
}

void ScaleModule::tareBox() {
  _boxTareRaw = _filteredRaw;
}

float ScaleModule::calibrateWithKnownWeight(float refGrams) {
  if (refGrams <= 0.0f) return _scaleFactor;

  int64_t sum = 0;
  uint8_t collected = 0;
  unsigned long tStart = millis();
  while (collected < 32 && (millis() - tStart < 1500)) {
    if (_hx.is_ready()) {
      sum += _hx.read();
      collected++;
    }
  }
  if (collected > 0) {
    long calRaw = static_cast<long>(sum / collected);
    float newK = static_cast<float>(calRaw - _systemZeroRaw) / refGrams;
    if (newK > 1.0f) {
      _scaleFactor = newK;
      _filteredRaw = calRaw;
      resetFilter();
    }
  }
  return _scaleFactor;
}

float ScaleModule::getNetMass() const {
  return static_cast<float>(_filteredRaw - _boxTareRaw) / _scaleFactor;
}

float ScaleModule::getGrossMassFromZero() const {
  return static_cast<float>(_filteredRaw - _systemZeroRaw) / _scaleFactor;
}

float ScaleModule::getScaleFactor() const {
  return _scaleFactor;
}

bool ScaleModule::isStable() const {
  // Chi ket luan on dinh khi da thu thap du so mau trong cua so loc
  if (_validSamples < _winSize) return false;

  long minRaw = _avgBuf[0];
  long maxRaw = _avgBuf[0];
  for (uint8_t i = 1; i < _winSize; ++i) {
    if (_avgBuf[i] < minRaw) minRaw = _avgBuf[i];
    if (_avgBuf[i] > maxRaw) maxRaw = _avgBuf[i];
  }
  float spanGrams = static_cast<float>(maxRaw - minRaw) / _scaleFactor;
  return spanGrams < STABLE_EPSILON_G;
}

bool ScaleModule::isOverloaded() const {
  return getGrossMassFromZero() > LOADCELL_MAX_G;
}
