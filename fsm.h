#pragma once
#include <Arduino.h>
#include "config.h"
#include "storage.h"
#include "scale.h"
#include "actuators.h"
#include "ui.h"

class ControllerFSM {
public:
  ControllerFSM(StorageManager& storage,
                ScaleModule& scale,
                ActuatorsModule& actuators,
                UiModule& ui);

  void begin();
  void update();

private:
  StorageManager& _storage;
  ScaleModule&    _scale;
  ActuatorsModule&_actuators;
  UiModule&       _ui;

  PersistentData  _data;
  SystemState     _state = S_IDLE;
  ErrorCode       _error = ERR_NONE;

  unsigned long   _stateEnterMs = 0;
  unsigned long   _fillStartMs  = 0;
  uint8_t         _topupCount   = 0;
  bool            _kUpdatedThisCycle = false;
  float           _lastError    = 0.0f;

  // Chong nhieu cam bien phat hien hop E3F-DS30C4
  bool            _boxPresent   = false;
  bool            _lastRawBox   = false;
  unsigned long   _boxDebounceMs= 0;

  void updateBoxSensor();
  void handleKeypad();
  void enterState(SystemState nextState);
  void triggerError(ErrorCode err);
};
