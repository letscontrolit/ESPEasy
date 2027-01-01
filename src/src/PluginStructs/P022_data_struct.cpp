
#include "../PluginStructs/P022_data_struct.h"

#ifdef USES_P022

bool P022_data_struct::p022_is_init(uint8_t address) {
  if ((address < PCA9685_ADDRESS) || (address > PCA9685_MAX_ADDRESS)) { return false; }
  uint32_t address_offset = address - PCA9685_ADDRESS;

  if (address_offset < 32) {
    return initializeState_lo & (1 << address_offset);
  } else {
    return initializeState_hi & (1 << (address_offset - 32));
  }
}

bool P022_data_struct::p022_set_init(uint8_t address) {
  if ((address < PCA9685_ADDRESS) || (address > PCA9685_MAX_ADDRESS)) { return false; }
  uint32_t address_offset = address - PCA9685_ADDRESS;

  if (address_offset < 32) {
    initializeState_lo |= (1 << address_offset);
  } else {
    initializeState_hi |= (1 << (address_offset - 32));
  }
  return true;
}

bool P022_data_struct::p022_clear_init(uint8_t address) {
  if ((address < PCA9685_ADDRESS) || (address > PCA9685_MAX_ADDRESS)) { return false; }
  uint32_t address_offset = address - PCA9685_ADDRESS;

  if (address_offset < 32) {
    initializeState_lo &= ~(1 << address_offset);
  } else {
    initializeState_hi &= ~(1 << (address_offset - 32));
  }
  return true;
}

// ********************************************************************************
// PCA9685 config
// ********************************************************************************
void P022_data_struct::Plugin_022_writeRegister(int i2cAddress, int regAddress, uint8_t data) {
  I2C_write8_reg(i2cAddress, regAddress, data);
}

// ********************************************************************************
// PCA9685 write
// ********************************************************************************
void P022_data_struct::Plugin_022_Off(int address, int pin)
{
  Plugin_022_Write(address, pin, 0);
}

void P022_data_struct::Plugin_022_On(int address, int pin)
{
  Plugin_022_Write(address, pin, PCA9685_MAX_PWM);
}

void P022_data_struct::Plugin_022_Write(int address, int Par1, int Par2)
{
  stopFade(Par1); // A new value replaces a running fade
  writePWM(address, Par1, Par2);
}

void P022_data_struct::writePWM(int address, int Par1, int Par2)
{
  int i2cAddress = address;

  // boolean success = false;
  int regAddress = Par1 == -1
                   ? PCA9685_ALLLED_REG
                   : PCA9685_LED0 + 4 * Par1;
  uint16_t LED_ON  = 0;
  uint16_t LED_OFF = Par2;

  Wire.beginTransmission(i2cAddress);
  Wire.write(regAddress);
  Wire.write(lowByte(LED_ON));
  Wire.write(highByte(LED_ON));
  Wire.write(lowByte(LED_OFF));
  Wire.write(highByte(LED_OFF));
  Wire.endTransmission();
}

// ********************************************************************************
// PCA9685 fade, without blocking
// ********************************************************************************
void P022_data_struct::startFade(int pin, uint16_t fromPwm, uint16_t toPwm, uint32_t duration_ms)
{
  if ((pin < 0) || (pin > PCA9685_MAX_PINS)) { return; }
  P022_fade_t& fade = _fades[pin];

  // When still fading, continue from the current value
  if (!bitRead(_activeFades, pin)) {
    fade.currentPwm = fromPwm;
  }
  fade.fromPwm     = fade.currentPwm;
  fade.toPwm       = toPwm;
  fade.duration_ms = duration_ms;
  fade.start       = millis();
  bitSet(_activeFades, pin);
}

void P022_data_struct::stopFade(int pin)
{
  if (pin == -1) { // All pins
    _activeFades = 0;
  } else if ((pin >= 0) && (pin <= PCA9685_MAX_PINS)) {
    bitClear(_activeFades, pin);
  }
}

void P022_data_struct::processFades(int address)
{
  if (_activeFades == 0) { return; }

  for (int pin = 0; pin <= PCA9685_MAX_PINS; ++pin) {
    if (bitRead(_activeFades, pin)) {
      P022_fade_t& fade      = _fades[pin];
      const uint32_t elapsed = timePassedSince(fade.start);
      const bool     done    = elapsed >= fade.duration_ms;
      uint16_t newPwm        = fade.toPwm;

      if (!done) {
        const int32_t diff = static_cast<int32_t>(fade.toPwm) - fade.fromPwm;
        newPwm = fade.fromPwm + static_cast<int32_t>((static_cast<int64_t>(diff) * elapsed) / fade.duration_ms);
      }

      // Always write the final value
      if (done || (newPwm != fade.currentPwm)) {
        writePWM(address, pin, newPwm);
        fade.currentPwm = newPwm;
      }

      if (done) {
        stopFade(pin);
      }
    }
  }
}

void P022_data_struct::Plugin_022_Frequency(int address, uint16_t freq)
{
  int i2cAddress = address;

  // Keep within the supported range, 0 = not set, use default
  if ((freq == 0) || (freq > PCA9685_MAX_FREQUENCY)) {
    freq = PCA9685_MAX_FREQUENCY;
  } else if (freq < PCA9685_MIN_FREQUENCY) {
    freq = PCA9685_MIN_FREQUENCY;
  }

  Plugin_022_writeRegister(i2cAddress, PLUGIN_022_PCA9685_MODE1, (uint8_t)0x0);
  freq *= 0.9f;

  //  prescale = 25000000 / 4096;
  uint16_t prescale = 6103;

  prescale /=  freq;
  prescale -= 1;

  if (prescale > 0xFF) { prescale = 0xFF; } // 8 bit register, lowest possible frequency
  const uint8_t oldmode = I2C_read8_reg(i2cAddress, PLUGIN_022_PCA9685_MODE1);
  const uint8_t newmode = (oldmode & 0x7f) | 0x10;

  Plugin_022_writeRegister(i2cAddress, PLUGIN_022_PCA9685_MODE1, (uint8_t)newmode);
  Plugin_022_writeRegister(i2cAddress, 0xfe,                     (uint8_t)prescale); // prescale register
  Plugin_022_writeRegister(i2cAddress, PLUGIN_022_PCA9685_MODE1, (uint8_t)oldmode);
  delayMicroseconds(5000);
  Plugin_022_writeRegister(i2cAddress, PLUGIN_022_PCA9685_MODE1, (uint8_t)oldmode | 0xa1);
}

void P022_data_struct::Plugin_022_initialize(int address)
{
  int i2cAddress = address;

  // default mode is open drain output, drive leds connected to VCC
  Plugin_022_writeRegister(i2cAddress, PLUGIN_022_PCA9685_MODE1, (uint8_t)0x01);      // reset the device
  delay(1);
  Plugin_022_writeRegister(i2cAddress, PLUGIN_022_PCA9685_MODE1, (uint8_t)0b10100000); // set up for auto increment
  // Plugin_022_writeRegister(i2cAddress, PCA9685_MODE2, (uint8_t)0x10); // set to output
  p022_set_init(address);
}

String P022_data_struct::P022_logPrefix(int address) {
  return concat(formatToHex(address, F("PCA 0x"), 2),  F(": "));
}

String P022_data_struct::P022_logPrefix(int address, const __FlashStringHelper * poststr)
{
  return concat(P022_logPrefix(address), poststr);
}

void P022_data_struct::initModeFreq(int address, uint8_t mode2, uint16_t freq)
{
  if (!p022_is_init(address))
  {
    Plugin_022_initialize(address);
    Plugin_022_writeRegister(address, PCA9685_MODE2, mode2);
    Plugin_022_Frequency(address, freq);
  }
}

#endif // ifdef USES_P022
