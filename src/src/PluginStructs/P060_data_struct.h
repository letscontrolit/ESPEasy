#ifndef PLUGINSTRUCTS_P060_DATA_STRUCT_H
#define PLUGINSTRUCTS_P060_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"
#ifdef USES_P060

# include "../Helpers/OversamplingHelper.h"

struct P060_data_struct : public PluginTaskData_base {
public:

  P060_data_struct(uint8_t i2c_addr);
  P060_data_struct()          = delete;
  virtual ~P060_data_struct() = default;

  void  overSampleRead();

  // Returns false when the sensor can not be read
  bool  getValue(float& value);

private:

  bool readMCP3221(uint16_t& value);

  OversamplingHelper<uint32_t>Oversampling;

  uint8_t i2cAddress;
};

#endif // ifdef USES_P060
#endif // ifndef PLUGINSTRUCTS_P060_DATA_STRUCT_H
