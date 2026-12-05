#pragma once
#include <Arduino.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"

enum UiMode : uint8_t {
  UI_NORMAL = 0,   // Hien thi van hanh chinh
  UI_SET_MASS,     // Che do A: Nhap khoi luong dat M
  UI_CALIBRATE,    // Che do B: Nhap khoi luong qua can chuan
  UI_STATS         // Che do D: Xem thong ke (so hop, sai lech cuoi, he so K)
};

class UiModule {
public:
  void begin();
  char pollKey();  // Doc phim nhan tu ma tran 4x4

  UiMode getMode() const { return _mode; }
  void setMode(UiMode mode);

  String& getInputBuffer() { return _inputBuf; }
  void clearInput() { _inputBuf = ""; }
  void appendDigit(char d);

  void showTemporaryMessage(const char* line1, const char* line2, unsigned long durationMs = 1200);

  void render(SystemState state,
              ErrorCode err,
              float targetMass,
              float netMass,
              uint32_t boxCount,
              float lastError,
              float dropCompK);

private:
  LiquidCrystal_I2C _lcd{LCD_I2C_ADDR, LCD_COLS, LCD_ROWS};
  Keypad* _keypad = nullptr;

  UiMode _mode = UI_NORMAL;
  String _inputBuf = "";
  unsigned long _lastRenderMs = 0;

  bool _hasTempMsg = false;
  unsigned long _tempMsgUntil = 0;
  char _tempLine1[17] = {0};
  char _tempLine2[17] = {0};

  const char* stateToShortText(SystemState state) const;
  const char* errorToShortText(ErrorCode err) const;
};
