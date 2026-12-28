#ifndef PLUGINSTRUCTS_P068_DATA_STRUCT_H
#define PLUGINSTRUCTS_P068_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"
#ifdef USES_P068

// ==============================================
// P068_SHT3X LIBRARY - SHT3X.h
// =============================================

class P068_SHT3X : public PluginTaskData_base {
public:

  P068_SHT3X(uint8_t addr);
  P068_SHT3X() = delete;
  virtual ~P068_SHT3X() = default;

  // Returns true when new, valid, values are read.
  // On a checksum error the previous values are kept, when there is no (complete) response the values are set to NAN.
  bool        readFromSensor(void);

  float tmp    = NAN;
  float hum    = NAN;
  float tmpOff = 0.0f;

private:

  uint8_t _i2c_device_address;
};


#endif // ifdef USES_P068
#endif // ifndef PLUGINSTRUCTS_P068_DATA_STRUCT_H
