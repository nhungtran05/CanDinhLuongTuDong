#include "storage.h"
#include "config.h"
#include <EEPROM.h>

void StorageManager::begin() {
  // AVR EEPROM khong can khoi tao dac biet
}

uint8_t StorageManager::computeChecksum(const PersistentData& data) const {
  const uint8_t* raw = reinterpret_cast<const uint8_t*>(&data);
  uint8_t cs = 0;
  // Tinh XOR tren toan bo byte tru byte checksum cuoi cung
  for (size_t i = 0; i < sizeof(PersistentData) - 1; ++i) {
    cs ^= raw[i];
  }
  return cs;
}

void StorageManager::resetDefaults(PersistentData& data) {
  data.magic       = MAGIC_BYTE;
  data.scaleFactor = 420.0f;          // Gia tri khoi tao tham khao cho loadcell 1 kg
  data.dropCompK   = DEFAULT_DROP_K;
  data.targetMass  = DEFAULT_TARGET_G;
  data.boxCount    = 0;
  data.checksum    = computeChecksum(data);
  save(data);
}

void StorageManager::load(PersistentData& data) {
  EEPROM.get(EEPROM_START_ADDR, data);
  bool valid = (data.magic == MAGIC_BYTE) &&
               (data.checksum == computeChecksum(data)) &&
               !isnan(data.scaleFactor) && (data.scaleFactor > 1.0f) &&
               !isnan(data.dropCompK) && (data.dropCompK >= 0.0f) && (data.dropCompK <= DROP_K_MAX) &&
               !isnan(data.targetMass) && (data.targetMass >= MASS_MIN_G) && (data.targetMass <= MASS_MAX_G);

  if (!valid) {
    resetDefaults(data);
  }
}

void StorageManager::save(const PersistentData& data) {
  PersistentData copy = data;
  copy.magic = MAGIC_BYTE;
  copy.checksum = computeChecksum(copy);
  EEPROM.put(EEPROM_START_ADDR, copy);
}
