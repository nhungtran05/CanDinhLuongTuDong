#include "ui.h"

static char KEYMAP_MATRIX[KP_ROWS][KP_COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

void UiModule::begin() {
  _lcd.init();
  _lcd.backlight();
  _keypad = new Keypad(makeKeymap(KEYMAP_MATRIX),
                       const_cast<byte*>(KP_ROW_PINS),
                       const_cast<byte*>(KP_COL_PINS),
                       KP_ROWS, KP_COLS);
  _keypad->setDebounceTime(25);
}

char UiModule::pollKey() {
  return _keypad ? _keypad->getKey() : NO_KEY;
}

void UiModule::setMode(UiMode mode) {
  _mode = mode;
  _inputBuf = "";
  _hasTempMsg = false;
}

void UiModule::appendDigit(char d) {
  if (_inputBuf.length() < 5) {
    _inputBuf += d;
  }
}

void UiModule::showTemporaryMessage(const char* line1, const char* line2, unsigned long durationMs) {
  strncpy(_tempLine1, line1, 16);
  _tempLine1[16] = '\0';
  strncpy(_tempLine2, line2, 16);
  _tempLine2[16] = '\0';
  _hasTempMsg = true;
  _tempMsgUntil = millis() + durationMs;
}

const char* UiModule::stateToShortText(SystemState state) const {
  switch (state) {
    case S_IDLE:    return "IDLE";
    case S_RUN:     return "RUN ";
    case S_STOP:    return "STOP";
    case S_TARE:    return "TARE";
    case S_FAST:    return "FAST";
    case S_SLOW:    return "SLOW";
    case S_SETTLE:  return "SETL";
    case S_CHECK:   return "CHCK";
    case S_TOPUP:   return "TPUP";
    case S_RELEASE: return "RELS";
    case S_ERROR:   return "ERR!";
    default:        return "----";
  }
}

const char* UiModule::errorToShortText(ErrorCode err) const {
  switch (err) {
    case ERR_FILL_TIMEOUT: return "E01:QUA THOI GIAN";
    case ERR_BOX_LOST:     return "E02:MAT HOP     ";
    case ERR_INVALID_TARE: return "E03:LOI BI HOP  ";
    case ERR_OVERLOAD:     return "E04:QUA TAI CAN ";
    case ERR_ESTOP:        return "E05:DUNG KHAN   ";
    default:               return "ERR:KHONG XAC D.";
  }
}

void UiModule::render(SystemState state,
                      ErrorCode err,
                      float targetMass,
                      float netMass,
                      uint32_t boxCount,
                      float lastError,
                      float dropCompK) {
  unsigned long now = millis();
  if (now - _lastRenderMs < T_LCD_REFRESH) return;
  _lastRenderMs = now;

  char l1[17];
  char l2[17];

  if (_hasTempMsg) {
    if (now < _tempMsgUntil) {
      snprintf(l1, sizeof(l1), "%-16s", _tempLine1);
      snprintf(l2, sizeof(l2), "%-16s", _tempLine2);
      _lcd.setCursor(0, 0); _lcd.print(l1);
      _lcd.setCursor(0, 1); _lcd.print(l2);
      return;
    } else {
      _hasTempMsg = false;
    }
  }

  if (_mode == UI_SET_MASS) {
    snprintf(l1, sizeof(l1), "Dat M (20-500g):");
    snprintf(l2, sizeof(l2), "> %-7s #=Luu ", _inputBuf.c_str());
  } else if (_mode == UI_CALIBRATE) {
    snprintf(l1, sizeof(l1), "Hieu chuan (g): ");
    snprintf(l2, sizeof(l2), "> %-7s #=Tinh", _inputBuf.c_str());
  } else if (_mode == UI_STATS) {
    char errStr[8], kStr[8];
    dtostrf(lastError, 4, 2, errStr);
    dtostrf(dropCompK, 4, 2, kStr);
    snprintf(l1, sizeof(l1), "Hop:%-4lu K:%sg", static_cast<unsigned long>(boxCount), kStr);
    snprintf(l2, sizeof(l2), "Sai lech:%sg  ", errStr);
  } else {
    // Man hinh van hanh chinh (UI_NORMAL)
    char mStr[8], wStr[8];
    dtostrf(targetMass, 3, 0, mStr);
    dtostrf(netMass, 5, 1, wStr);
    snprintf(l1, sizeof(l1), "M:%sg  Hop:%-4lu", mStr, static_cast<unsigned long>(boxCount));

    if (state == S_ERROR) {
      snprintf(l2, sizeof(l2), "%-16s", errorToShortText(err));
    } else {
      snprintf(l2, sizeof(l2), "%s  W:%sg ", stateToShortText(state), wStr);
    }
  }

  _lcd.setCursor(0, 0);
  _lcd.print(l1);
  _lcd.setCursor(0, 1);
  _lcd.print(l2);
}
