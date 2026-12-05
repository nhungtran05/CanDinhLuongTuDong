#include "fsm.h"

ControllerFSM::ControllerFSM(StorageManager& storage,
                             ScaleModule& scale,
                             ActuatorsModule& actuators,
                             UiModule& ui)
  : _storage(storage), _scale(scale), _actuators(actuators), _ui(ui) {}

void ControllerFSM::begin() {
  pinMode(PIN_SENSOR_BOX, INPUT_PULLUP); // Dau ra NPN cuc thu ho, tich cuc muc LOW

  _storage.begin();
  _storage.load(_data);

  _actuators.begin();
  _ui.begin();
  _scale.begin(_data.scaleFactor);

  _ui.showTemporaryMessage("CAN DINH LUONG", "Dang can bi 0...", 1000);
  _scale.tareSystemZero();

  enterState(S_IDLE);
}

void ControllerFSM::updateBoxSensor() {
  bool rawDetected = (digitalRead(PIN_SENSOR_BOX) == LOW);
  if (rawDetected != _lastRawBox) {
    _lastRawBox = rawDetected;
    _boxDebounceMs = millis();
  }
  if ((millis() - _boxDebounceMs) >= T_SENSOR_DEBOUNCE) {
    _boxPresent = rawDetected;
  }
}

void ControllerFSM::triggerError(ErrorCode err) {
  _error = err;
  _ui.setMode(UI_NORMAL);
  enterState(S_ERROR);
}

void ControllerFSM::enterState(SystemState nextState) {
  _state = nextState;
  _stateEnterMs = millis();

  switch (_state) {
    case S_IDLE:
      _actuators.gateClose();
      _actuators.beltStop();
      _actuators.setErrorAlarm(false);
      _scale.setFilterWindow(FILTER_WIN_STATIC);
      break;

    case S_RUN:
      _actuators.gateClose();
      _actuators.beltForward(BELT_PWM_RUN);
      _scale.setFilterWindow(FILTER_WIN_STATIC);
      break;

    case S_STOP:
      _actuators.beltStop();
      _scale.setFilterWindow(FILTER_WIN_STATIC);
      break;

    case S_TARE:
      _scale.setFilterWindow(FILTER_WIN_STATIC);
      _scale.resetFilter();
      break;

    case S_FAST:
      _fillStartMs = millis();
      _topupCount = 0;
      _kUpdatedThisCycle = false;
      _scale.setFilterWindow(FILTER_WIN_FILL);
      _actuators.gateFast();
      break;

    case S_SLOW:
      _scale.setFilterWindow(FILTER_WIN_FILL);
      _actuators.gateSlow();
      break;

    case S_SETTLE:
      _actuators.gateClose();
      _scale.setFilterWindow(FILTER_WIN_STATIC);
      _scale.resetFilter();
      break;

    case S_CHECK:
      _actuators.gateClose();
      break;

    case S_TOPUP:
      _actuators.gateSlow();
      break;

    case S_RELEASE:
      _actuators.gateClose();
      _actuators.beltForward(BELT_PWM_RUN);
      break;

    case S_ERROR:
      _actuators.gateClose();
      _actuators.beltStop();
      _actuators.setErrorAlarm(true);
      break;
  }
}

void ControllerFSM::handleKeypad() {
  char key = _ui.pollKey();
  if (key == NO_KEY) return;

  // Nhap chu so 0-9
  if (key >= '0' && key <= '9') {
    if (_ui.getMode() == UI_SET_MASS || _ui.getMode() == UI_CALIBRATE) {
      _ui.appendDigit(key);
    }
    return;
  }

  // Phim '*': Xoa so dang nhap hoac reset loi khi o S_ERROR
  if (key == '*') {
    if (_state == S_ERROR) {
      _error = ERR_NONE;
      _ui.setMode(UI_NORMAL);
      enterState(S_IDLE);
    } else if (_ui.getMode() == UI_SET_MASS || _ui.getMode() == UI_CALIBRATE) {
      _ui.clearInput();
    } else if (_ui.getMode() == UI_STATS) {
      _ui.setMode(UI_NORMAL);
    }
    return;
  }

  // Cac phim cau hinh A, B, C chi cho phep khi he thong dang dung (S_IDLE)
  if (key == 'A' && _state == S_IDLE) {
    _ui.setMode(UI_SET_MASS);
    return;
  }

  if (key == 'B' && _state == S_IDLE) {
    _ui.setMode(UI_CALIBRATE);
    return;
  }

  if (key == 'C' && _state == S_IDLE) {
    _ui.setMode(UI_NORMAL);
    _scale.tareSystemZero();
    _ui.showTemporaryMessage("CAN BI DIEM 0", "Da dat ve 0.0g", 1000);
    return;
  }

  // Phim 'D': Chuyen doi qua lai man hinh thong ke
  if (key == 'D') {
    if (_ui.getMode() == UI_STATS) {
      _ui.setMode(UI_NORMAL);
    } else if (_ui.getMode() == UI_NORMAL) {
      _ui.setMode(UI_STATS);
    }
    return;
  }

  // Phim '#': Xac nhan nhap lieu, bat dau chay hoac dung khan cap
  if (key == '#') {
    UiMode mode = _ui.getMode();
    if (mode == UI_SET_MASS) {
      float val = _ui.getInputBuffer().toFloat();
      if (val >= MASS_MIN_G && val <= MASS_MAX_G) {
        _data.targetMass = val;
        _storage.save(_data);
        _ui.setMode(UI_NORMAL);
        _ui.showTemporaryMessage("DA LUU KHOI LUONG", "San sang chay (#)", 1000);
      } else {
        _ui.clearInput();
        _ui.showTemporaryMessage("GIA TRI KHONG HOP", "Nhap 20 - 500 g", 1200);
      }
    } else if (mode == UI_CALIBRATE) {
      float refG = _ui.getInputBuffer().toFloat();
      if (refG >= 10.0f && refG <= 1000.0f) {
        _ui.showTemporaryMessage("DANG HIEU CHUAN", "Giu yen qua can..", 800);
        float newK = _scale.calibrateWithKnownWeight(refG);
        _data.scaleFactor = newK;
        _storage.save(_data);
        _ui.setMode(UI_NORMAL);
        _ui.showTemporaryMessage("HIEU CHUAN XONG", "Da luu he so k", 1000);
      } else {
        _ui.clearInput();
        _ui.showTemporaryMessage("QUA CAN KHONG HOP", "Nhap 10 - 1000 g", 1200);
      }
    } else {
      // Dang o man hinh van hanh binh thuong
      if (_state == S_IDLE) {
        _ui.setMode(UI_NORMAL);
        enterState(S_RUN);
      } else if (_state != S_ERROR) {
        // Dang chay -> Dung khan cap ngay lap tuc
        triggerError(ERR_ESTOP);
      }
    }
  }
}

void ControllerFSM::update() {
  // 1. Luon cap nhat cam bien, can va ban phim o moi chu ky vong lap
  _scale.update();
  updateBoxSensor();
  handleKeypad();

  unsigned long now = millis();

  // 2. Giam sat bao ve qua tai loadcell toan cuc (Muc 4.7)
  if (_state != S_IDLE && _state != S_ERROR && _scale.isOverloaded()) {
    triggerError(ERR_OVERLOAD);
    return;
  }

  // 3. May trang thai huu han 10 trang thai (Hinh 4.1 & Bang 4.1)
  switch (_state) {
    case S_IDLE:
      // Cho nguoi van hanh nhan '#'
      break;

    case S_RUN:
      if (_boxPresent) {
        enterState(S_STOP);
      }
      break;

    case S_STOP:
      // Cho T_STOP (500 ms) de hop va be can het dao dong co khi
      if (now - _stateEnterMs >= T_STOP_SETTLE) {
        if (!_boxPresent) {
          // Hop truot qua vi tri hoac bi lay ra
          triggerError(ERR_INVALID_TARE);
        } else {
          enterState(S_TARE);
        }
      }
      break;

    case S_TARE:
      // Cho so doc on dinh de lay khoi luong bi hop rong
      if (_scale.isStable()) {
        float emptyBoxG = _scale.getGrossMassFromZero();
        if (emptyBoxG < TARE_MIN_G || emptyBoxG > TARE_MAX_G) {
          triggerError(ERR_INVALID_TARE);
        } else {
          _scale.tareBox(); // Dat R0 lam diem khong cho hop hien tai
          enterState(S_FAST);
        }
      } else if (now - _stateEnterMs > 3000) {
        // Khong on dinh duoc sau 3 giay (rung dong qua muc)
        triggerError(ERR_INVALID_TARE);
      }
      break;

    case S_FAST: {
      if (!_boxPresent) {
        triggerError(ERR_BOX_LOST);
        break;
      }
      if (now - _fillStartMs > T_FILL_TIMEOUT) {
        triggerError(ERR_FILL_TIMEOUT);
        break;
      }

      float netG = _scale.getNetMass();
      // Dieu kien chuyen xa nhanh -> xa cham: m >= M - Delta - K (Cong thuc 4.4)
      float slowThreshold = _data.targetMass - SLOW_WINDOW_DELTA - _data.dropCompK;
      if (netG >= slowThreshold) {
        enterState(S_SLOW);
      }
      break;
    }

    case S_SLOW: {
      if (!_boxPresent) {
        triggerError(ERR_BOX_LOST);
        break;
      }
      if (now - _fillStartMs > T_FILL_TIMEOUT) {
        triggerError(ERR_FILL_TIMEOUT);
        break;
      }

      float netG = _scale.getNetMass();
      // Dieu kien dong van: m >= M - K (Cong thuc 4.5)
      float stopThreshold = _data.targetMass - _data.dropCompK;
      if (netG >= stopThreshold) {
        enterState(S_SETTLE);
      }
      break;
    }

    case S_SETTLE:
      // Dong van, cho toi thieu T_VALVE_SETTLE (600 ms) va tin hieu can on dinh
      if ((now - _stateEnterMs >= T_VALVE_SETTLE) && _scale.isStable()) {
        enterState(S_CHECK);
      } else if (now - _stateEnterMs > 4000) {
        // Qua thoi gian cho on dinh van kiem tra de tranh treo may
        enterState(S_CHECK);
      }
      break;

    case S_CHECK: {
      float finalNetG = _scale.getNetMass();
      float errG = finalNetG - _data.targetMass; // e = m_cuoi - M
      _lastError = errG;

      // Chi cap nhat he so bu K o lan kiem tra dau tien (truoc khi bo sung xung)
      // Cong thuc (4.7): K_{n+1} = K_n + alpha * e_n
      if (!_kUpdatedThisCycle) {
        _data.dropCompK = constrain(_data.dropCompK + LEARN_ALPHA * errG, 0.0f, DROP_K_MAX);
        _kUpdatedThisCycle = true;
      }

      // Neu thieu qua dung sai (-0.5 g) va chua qua 3 lan bo sung -> nhap xung nho
      if (errG < -MASS_TOLERANCE_G && _topupCount < MAX_TOPUP_COUNT) {
        _topupCount++;
        enterState(S_TOPUP);
      } else {
        _data.boxCount++;
        _storage.save(_data);
        enterState(S_RELEASE);
      }
      break;
    }

    case S_TOPUP:
      // Mo van goc xa cham trong T_TOPUP_PULSE (140 ms) roi dong lai cho on dinh
      if (now - _stateEnterMs >= T_TOPUP_PULSE) {
        enterState(S_SETTLE);
      }
      break;

    case S_RELEASE:
      // Chay bang tai day hop thanh pham ra khoi be can
      // Dam bao da chay du T_BOX_RELEASE va hop cu da roi khoi cam bien E3F
      if ((now - _stateEnterMs >= T_BOX_RELEASE) && !_boxPresent) {
        enterState(S_RUN);
      } else if (now - _stateEnterMs >= (T_BOX_RELEASE * 2)) {
        // Neu hop ke tiep da tien sat vao cam bien thi chuyen sang S_RUN
        enterState(S_RUN);
      }
      break;

    case S_ERROR:
      // Giu van dong, bang tai dung cho den khi nhan phim '*'
      break;
  }

  // 4. Cap nhat hien thi LCD dinh ky
  _ui.render(_state,
             _error,
             _data.targetMass,
             _scale.getNetMass(),
             _data.boxCount,
             _lastError,
             _data.dropCompK);
}
