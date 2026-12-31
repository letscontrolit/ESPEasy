#include "../Helpers/BusCmd_Handler_I2C.h"

#if FEATURE_BUS_COMMAND

# include <Wire.h>

/**
 * Constructor BusCmd_Handler_I2C
 */
BusCmd_Handler_I2C::BusCmd_Handler_I2C(uint8_t  i2cAddress,
                                       TwoWire *wire)
  : _i2cAddress(i2cAddress), _wire(wire)
{
  //
}

bool BusCmd_Handler_I2C::init() {
  return nullptr != _wire && _i2cAddress > 0 && _i2cAddress < 128;
}

/**
 * selectRegister: Send the 8 or 16 bit register address, before reading from that register
 */
bool BusCmd_Handler_I2C::selectRegister(uint16_t reg,
                                        bool     wideReg) {
  // A 16 bit register address is sent MSB first
  return wideReg ? I2C_write16(_i2cAddress, reg) : I2C_write8(_i2cAddress, reg);
}

/**
 * writeWideREG: Write the nrBytes least significant bytes of data, MSB first, to a 16 bit register
 */
bool BusCmd_Handler_I2C::writeWideREG(uint16_t reg,
                                      uint32_t data,
                                      uint8_t  nrBytes) {
  _wire->beginTransmission(_i2cAddress);
  _wire->write((uint8_t)(reg >> 8));
  _wire->write((uint8_t)reg);

  while (nrBytes > 0) {
    --nrBytes;
    _wire->write((uint8_t)(data >> (8 * nrBytes)));
  }
  return _wire->endTransmission() == 0;
}

uint8_t BusCmd_Handler_I2C::read8u() {
  return I2C_read8(_i2cAddress, &_ok);
}

uint16_t BusCmd_Handler_I2C::read16u() {
  return I2C_read16(_i2cAddress, &_ok);
}

uint32_t BusCmd_Handler_I2C::read24u() {
  return I2C_read24(_i2cAddress, &_ok);
}

uint32_t BusCmd_Handler_I2C::read32u() {
  return I2C_read32(_i2cAddress, &_ok);
}

uint8_t BusCmd_Handler_I2C::read8uREG(uint16_t reg,
                                      bool     wideReg) {
  if (wideReg) {
    _ok = selectRegister(reg, wideReg);
    return _ok ? read8u() : 0;
  }
  return I2C_read8_reg(_i2cAddress, reg, &_ok);
}

uint16_t BusCmd_Handler_I2C::read16uREG(uint16_t reg,
                                        bool     wideReg) {
  if (wideReg) {
    _ok = selectRegister(reg, wideReg);
    return _ok ? read16u() : 0;
  }
  return I2C_read16_reg(_i2cAddress, reg, &_ok);
}

uint32_t BusCmd_Handler_I2C::read24uREG(uint16_t reg,
                                        bool     wideReg) {
  if (wideReg) {
    _ok = selectRegister(reg, wideReg);
    return _ok ? read24u() : 0;
  }
  return I2C_read24_reg(_i2cAddress, reg, &_ok);
}

uint32_t BusCmd_Handler_I2C::read32uREG(uint16_t reg,
                                        bool     wideReg) {
  if (wideReg) {
    _ok = selectRegister(reg, wideReg);
    return _ok ? read32u() : 0;
  }
  return I2C_read32_reg(_i2cAddress, reg, &_ok);
}

BUS_CMD_BYTE_DATA BusCmd_Handler_I2C::read8uB(uint32_t size) {
  BUS_CMD_BYTE_DATA  data_b;

  #ifdef ESP32

  if (size > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(size)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), size));
      # endif // ifndef BUILD_NO_DEBUG
      return data_b;
    }
  }
  #endif // ifdef ESP32
  data_b.reserve(size);

  _wire->requestFrom(_i2cAddress, size);

  for (uint32_t i = 0; i < size; ++i) {
    data_b.push_back(_wire->read());
  }
  #ifdef ESP32

  if (size > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return data_b;
}

BUS_CMD_WIDE_DATA BusCmd_Handler_I2C::read16uW(uint32_t size) {
  BUS_CMD_WIDE_DATA  data_w;

  #ifdef ESP32

  if ((size * 2) > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(size * 2)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), size * 2));
      # endif // ifndef BUILD_NO_DEBUG
      return data_w;
    }
  }
  #endif // ifdef ESP32
  data_w.reserve(size);

  _wire->requestFrom(_i2cAddress, size * 2);

  for (uint32_t i = 0; i < size; ++i) {
    data_w.push_back((_wire->read() << 8) | _wire->read());
  }
  #ifdef ESP32

  if ((size * 2) > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return data_w;
}

BUS_CMD_BYTE_DATA BusCmd_Handler_I2C::read8uBREG(uint16_t reg,
                                                   uint32_t size,
                                                   bool     wideReg) {
  BUS_CMD_BYTE_DATA  data_b;

  #ifdef ESP32

  if (size > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(size)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), size));
      # endif // ifndef BUILD_NO_DEBUG
      return data_b;
    }
  }
  #endif // ifdef ESP32
  data_b.reserve(size);

  if (selectRegister(reg, wideReg) && (_wire->requestFrom(_i2cAddress, size) == size)) {
    for (uint32_t i = 0; i < size; ++i) {
      data_b.push_back(_wire->read());
    }
  }
  #ifdef ESP32

  if (size > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return data_b;
}

BUS_CMD_WIDE_DATA BusCmd_Handler_I2C::read16uWREG(uint16_t reg,
                                                     uint32_t size,
                                                     bool     wideReg) {
  BUS_CMD_WIDE_DATA  data_w;

  #ifdef ESP32

  if ((size * 2) > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(size * 2)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), size * 2));
      # endif // ifndef BUILD_NO_DEBUG
      return data_w;
    }
  }
  #endif // ifdef ESP32
  data_w.reserve(size);

  if (selectRegister(reg, wideReg) && (_wire->requestFrom(_i2cAddress, size * 2) == size * 2)) {
    for (uint32_t i = 0; i < size; ++i) {
      data_w.push_back((_wire->read() << 8) | _wire->read());
    }
  }
  #ifdef ESP32

  if ((size * 2) > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return data_w;
}

#if FEATURE_BUSCMD_STRING
String BusCmd_Handler_I2C::readString(uint32_t len) {
  String result;

  # ifdef ESP32

  if (len > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(len)) { // 0 return on error
      #  ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), len));
      #  endif // ifndef BUILD_NO_DEBUG
      return result;
    }
  }
  # endif // ifdef ESP32
  result.reserve(len);

  # ifdef ESP32
  const size_t maxBytesPerChunk = len;
  # endif // ifdef ESP32
  # ifdef ESP8266
  constexpr size_t maxBytesPerChunk = 128; // Chuncked in 32 byte blocks
  # endif // ifdef ESP8266
  size_t index = 0;

  while (index < len) {
    const size_t bytesRemaining = len - index;
    const size_t bytesThisChunk = min(bytesRemaining, maxBytesPerChunk);
    const size_t endIndex       = index + bytesThisChunk;
    const bool   isLastChunk    = (bytesRemaining <= maxBytesPerChunk);
    _wire->requestFrom(_i2cAddress, bytesThisChunk, isLastChunk);

    for (; index < endIndex; ++index) {
      # ifndef BUILD_NO_DEBUG

      if (_wire->available() < 1) {
        addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error reading data, got just: %u from %u requested bytes"), index, bytesThisChunk));
        break;
      }
      # endif // ifndef BUILD_NO_DEBUG
      const uint8_t c = _wire->read();

      if (c != 0) {
        result += static_cast<char>(c);
      }
    }
  }

  # ifdef ESP32

  if (len > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  # endif // ifdef ESP32
  return result;
}

String BusCmd_Handler_I2C::readStringREG(uint16_t reg,
                                         uint32_t len,
                                         bool     wideReg) {
  String result;

  # ifdef ESP32

  if (len > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(len)) { // 0 return on error
      #  ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), len));
      #  endif // ifndef BUILD_NO_DEBUG
      return result;
    }
  }
  # endif // ifdef ESP32

  result.reserve(len);
  _wire->requestFrom(_i2cAddress, len);

  if (selectRegister(reg, wideReg) && (_wire->requestFrom(_i2cAddress, len) == len)) {
    for (uint32_t i = 0; i < len; ++i) {
      result += static_cast<char>(_wire->read());
    }
  }
  # ifdef ESP32

  if (len > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  # endif // ifdef ESP32
  return result;
}

#endif // if FEATURE_BUSCMD_STRING

bool BusCmd_Handler_I2C::write8u(uint8_t data) {
  return I2C_write8(_i2cAddress, data);
}

bool BusCmd_Handler_I2C::write16u(uint16_t data) {
  return I2C_write16(_i2cAddress, data);
}

bool BusCmd_Handler_I2C::write24u(uint32_t data) {
  return I2C_write24(_i2cAddress, data);
}

bool BusCmd_Handler_I2C::write32u(uint32_t data) {
  return I2C_write32(_i2cAddress, data);
}

bool BusCmd_Handler_I2C::write8uREG(uint16_t reg,
                                    uint8_t  data,
                                    bool     wideReg) {
  if (wideReg) {
    return writeWideREG(reg, data, 1);
  }
  return I2C_write8_reg(_i2cAddress, reg, data);
}

bool BusCmd_Handler_I2C::write16uREG(uint16_t reg,
                                     uint16_t data,
                                     bool     wideReg) {
  if (wideReg) {
    return writeWideREG(reg, data, 2);
  }
  return I2C_write16_reg(_i2cAddress, reg, data);
}

bool BusCmd_Handler_I2C::write24uREG(uint16_t reg,
                                     uint32_t data,
                                     bool     wideReg) {
  if (wideReg) {
    return writeWideREG(reg, data, 3);
  }
  return I2C_write24_reg(_i2cAddress, reg, data);
}

bool BusCmd_Handler_I2C::write32uREG(uint16_t reg,
                                     uint32_t data,
                                     bool     wideReg) {
  if (wideReg) {
    return writeWideREG(reg, data, 4);
  }
  return I2C_write32_reg(_i2cAddress, reg, data);
}

uint32_t BusCmd_Handler_I2C::write8uB(const BUS_CMD_BYTE_DATA &data) {
  const size_t size = data.size();

  #ifdef ESP32

  if (size > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(size)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), size));
      # endif // ifndef BUILD_NO_DEBUG
      return 0;
    }
  }
  #endif // ifdef ESP32
  _wire->beginTransmission(_i2cAddress);

  for (size_t itb = 0; itb < size; ++itb) {
    _wire->write(data[itb]);
  }
  const bool result = _wire->endTransmission() == 0; // Must be sent before the buffer is resized

  #ifdef ESP32

  if (size > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return result;
}

uint32_t BusCmd_Handler_I2C::write16uW(const BUS_CMD_WIDE_DATA &data) {
  const size_t size = data.size();

  #ifdef ESP32

  if ((size * 2) > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(size * 2)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), size * 2));
      # endif // ifndef BUILD_NO_DEBUG
      return 0;
    }
  }
  #endif // ifdef ESP32
  _wire->beginTransmission(_i2cAddress);

  for (size_t itw = 0; itw < size; ++itw) {
    _wire->write((uint8_t)(data[itw] >> 8));
    _wire->write((uint8_t)(data[itw] & 0xFF));
  }
  const bool result = _wire->endTransmission() == 0; // Must be sent before the buffer is resized

  #ifdef ESP32

  if ((size * 2) > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return result;
}

uint32_t BusCmd_Handler_I2C::write8uBREG(uint16_t            reg,
                                         const BUS_CMD_BYTE_DATA &data,
                                         bool                wideReg) {
  const size_t size = data.size();

  #ifdef ESP32
  const size_t bufSize = size + (wideReg ? 2 : 1); // Including the register address

  if (bufSize > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(bufSize)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), bufSize));
      # endif // ifndef BUILD_NO_DEBUG
      return 0;
    }
  }
  #endif // ifdef ESP32
  _wire->beginTransmission(_i2cAddress);

  if (wideReg) {
    _wire->write((uint8_t)(reg >> 8));
  }
  _wire->write((uint8_t)reg);

  for (size_t itb = 0; itb < size; ++itb) {
    _wire->write(data[itb]);
  }
  const bool result = _wire->endTransmission() == 0; // Must be sent before the buffer is resized

  #ifdef ESP32

  if (bufSize > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return result;
}

uint32_t BusCmd_Handler_I2C::write16uWREG(uint16_t             reg,
                                          const BUS_CMD_WIDE_DATA &data,
                                          bool                 wideReg) {
  const size_t size = data.size();

  #ifdef ESP32
  const size_t bufSize = size * 2 + (wideReg ? 2 : 1); // Including the register address

  if (bufSize > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(bufSize)) { // 0 return on error
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), bufSize));
      # endif // ifndef BUILD_NO_DEBUG
      return 0;
    }
  }
  #endif // ifdef ESP32
  _wire->beginTransmission(_i2cAddress);

  if (wideReg) {
    _wire->write((uint8_t)(reg >> 8));
  }
  _wire->write((uint8_t)reg);

  for (size_t itw = 0; itw < size; ++itw) {
    _wire->write((uint8_t)(data[itw] >> 8));
    _wire->write((uint8_t)(data[itw] & 0xFF));
  }
  const bool result = _wire->endTransmission() == 0; // Must be sent before the buffer is resized

  #ifdef ESP32

  if (bufSize > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  #endif // ifdef ESP32
  return result;
}

#if FEATURE_BUSCMD_STRING
uint32_t BusCmd_Handler_I2C::writeString(const String& data) {
  const size_t len = data.length();

  # ifdef ESP32

  if (len > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(len)) { // 0 return on error
      #  ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), len));
      #  endif // ifndef BUILD_NO_DEBUG
      return 0;
    }
  }
  # endif // ifdef ESP32
  _wire->beginTransmission(_i2cAddress);

  for (size_t its = 0; its < len; ++its) {
    _wire->write(data[its]);
  }
  const bool result = _wire->endTransmission() == 0; // Must be sent before the buffer is resized

  # ifdef ESP32

  if (len > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  # endif // ifdef ESP32
  return result;
}

uint32_t BusCmd_Handler_I2C::writeStringReg(uint16_t      reg,
                                            const String& data,
                                            bool          wideReg) {
  const size_t len = data.length();

  # ifdef ESP32
  const size_t bufSize = len + (wideReg ? 2 : 1); // Including the register address

  if (bufSize > I2C_BUFFER_LENGTH) {
    if (!_wire->setBufferSize(bufSize)) { // 0 return on error
      #  ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_ERROR, strformat(F("I2C  : Error resizing buffer to size: %u"), bufSize));
      #  endif // ifndef BUILD_NO_DEBUG
      return 0;
    }
  }
  # endif // ifdef ESP32
  _wire->beginTransmission(_i2cAddress);

  if (wideReg) {
    _wire->write((uint8_t)(reg >> 8));
  }
  _wire->write((uint8_t)reg);

  for (size_t its = 0; its < len; ++its) {
    _wire->write(data[its]);
  }
  const bool result = _wire->endTransmission() == 0; // Must be sent before the buffer is resized

  # ifdef ESP32

  if (bufSize > I2C_BUFFER_LENGTH) {
    _wire->setBufferSize(I2C_BUFFER_LENGTH); // Restore default
  }
  # endif // ifdef ESP32
  return result;
}

#endif
#endif