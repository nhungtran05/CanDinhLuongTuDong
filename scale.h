#pragma once
#include <Arduino.h>
#include <HX711.h>
#include "config.h"

class ScaleModule {
public:
  void begin(float initialScaleFactor);
  void update();                           // Goi lien tuc trong loop()
  void setFilterWindow(uint8_t winSize);   // Chuyen doi N=6 (xa) / N=24 (tinh)
  void resetFilter();                      // Xoa bo dem khi doi trang thai

  void tareSystemZero();                   // Can bi diem 0 he thong (khi be trong)
  void tareBox();                          // Can bi khoi luong hop rong (R0)
  float calibrateWithKnownWeight(float refGrams); // Hieu chuan tim he so k

  float getNetMass() const;                // Khoi luong tinh vat lieu m (g)
  float getGrossMassFromZero() const;      // Tong tai tren loadcell (hop + vat lieu) (g)
  float getScaleFactor() const;
  bool isStable() const;                   // Kiem tra (max - min < 0.2 g)
  bool isOverloaded() const;               // Kiem tra tong tai > 900 g

private:
  HX711 _hx;
  float _scaleFactor = 420.0f;
  long  _systemZeroRaw = 0;                // Diem khong khi be can trong
  long  _boxTareRaw    = 0;                // Diem khong sau khi tru bi hop (R0)

  // Tang 1: Bo dem loc trung vi 3 mau
  long  _medBuf[3] = {0, 0, 0};
  uint8_t _medIdx = 0;
  uint8_t _medCount = 0;

  // Tang 2: Bo dem loc trung binh truot N mau (luu gia tri tho da qua trung vi)
  long  _avgBuf[FILTER_WIN_MAX];
  uint8_t _winSize = FILTER_WIN_STATIC;
  uint8_t _avgIdx = 0;
  uint8_t _validSamples = 0;

  long  _filteredRaw = 0;

  long median3(long a, long b, long c) const;
};
