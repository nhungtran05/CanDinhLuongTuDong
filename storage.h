#pragma once
#include <Arduino.h>

struct PersistentData {
  uint8_t magic;       // Byte nhan dien du lieu hop le (0xA5)
  float scaleFactor;   // He so hieu chuan k (ma dem / gam)
  float dropCompK;     // Luong bu dong roi K (gam)
  float targetMass;    // Khoi luong dat M (gam)
  uint32_t boxCount;   // Tong so hop da dong goi
  uint8_t checksum;    // Tong kiem tra XOR
};

class StorageManager {
public:
  void begin();
  void load(PersistentData& data);
  void save(const PersistentData& data);
  void resetDefaults(PersistentData& data);

private:
  static constexpr int EEPROM_START_ADDR = 0;
  static constexpr uint8_t MAGIC_BYTE = 0xA5;
  uint8_t computeChecksum(const PersistentData& data) const;
};
