#include "../PluginStructs/P024_data_struct.h"

#ifdef USES_P024

P024_data_struct::P024_data_struct(uint8_t i2c_addr) : i2cAddress(i2c_addr) {}

float P024_data_struct::readTemperature(uint8_t reg)
{
  uint16_t value{};

  if (!readRegister024(reg, value)) {
    return NAN;
  }
  float temp = value;

  temp *= .02f;
  temp -= 273.15f;
  return temp;
}

bool P024_data_struct::readRegister024(uint8_t reg, uint16_t& value) {
  Wire.beginTransmission(i2cAddress);
  Wire.write(reg);
  Wire.endTransmission(false);

  if (Wire.requestFrom(i2cAddress, (uint8_t)3) != 3) {
    return false;
  }
  value  = Wire.read();      // receive DATA
  value |= Wire.read() << 8; // receive DATA
  Wire.read();               // PEC, not checked
  return true;
}

#endif // ifdef USES_P024
