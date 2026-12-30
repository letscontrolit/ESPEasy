#include "../PluginStructs/P060_data_struct.h"


#ifdef USES_P060

P060_data_struct::P060_data_struct(uint8_t i2c_addr) : i2cAddress(i2c_addr) {}

void P060_data_struct::overSampleRead()
{
  uint16_t value{};

  if (readMCP3221(value)) {
    Oversampling.add(value);
  }
}

bool P060_data_struct::getValue(float& value)
{
  if (Oversampling.get(value)) {
    return true;
  }
  uint16_t rawValue{};

  if (readMCP3221(rawValue)) {
    value = rawValue;
    return true;
  }
  return false;
}

bool P060_data_struct::readMCP3221(uint16_t& value)
{
  if (Wire.requestFrom(i2cAddress, (uint8_t)2) != 2) {
    return false;
  }
  const uint8_t msb = Wire.read();
  const uint8_t lsb = Wire.read();

  value = (msb << 8) | lsb;
  return true;
}

#endif // ifdef USES_P060
