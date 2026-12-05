#include "config.h"
#include "storage.h"
#include "scale.h"
#include "actuators.h"
#include "ui.h"
#include "fsm.h"

StorageManager storage;
ScaleModule    scale;
ActuatorsModule actuators;
UiModule       ui;
ControllerFSM  controller(storage, scale, actuators, ui);

void setup() {
  controller.begin();
}

void loop() {
  controller.update();
}
