#ifndef HELPERS_HARDWARE_I2C_H
#define HELPERS_HARDWARE_I2C_H

#include "../../ESPEasy_common.h"

#if FEATURE_I2C

#include "../DataTypes/TaskIndex.h"
#include "../Helpers/Hardware_device_info.h"

void initI2C();

void I2CSelectHighClockSpeed(uint8_t i2cBus);
void I2CSelectLowClockSpeed(uint8_t i2cBus);
void I2CSelect_Max100kHz_ClockSpeed(uint8_t i2cBus);

// Select the I2C bus that is configured for the PCF & MCP GPIO extenders.
// Does nothing when only a single I2C bus is available.
void I2CSelectPCFMCP_bus();
void I2CForceResetBus_swap_pins(uint8_t i2cBus,
                                uint8_t address);

#if FEATURE_I2CMULTIPLEXER
bool    isI2CMultiplexerEnabled(uint8_t i2cBus);

void    I2CMultiplexerSelectByBusAndMux(uint8_t i2cBus,
                                        bool    singleMulti,
                                        int     muxPort);
void    I2CMultiplexerSelectByTaskIndex(taskIndex_t taskIndex);
void    I2CMultiplexerSelect(uint8_t i2cBus,
                             uint8_t i);

void    I2CMultiplexerOff(uint8_t i2cBus);

void    SetI2CMultiplexer(uint8_t i2cBus,
                          uint8_t toWrite);

uint8_t I2CMultiplexerMaxChannels(uint8_t i2cBus);

// void    I2CMultiplexerReset(uint8_t i2cBus);

bool    I2CMultiplexerPortSelectedForTask(taskIndex_t taskIndex);
#endif // if FEATURE_I2CMULTIPLEXER

// Save the currently selected I2C bus, clock speed and multiplexer channel(s),
// and restore these when the object goes out of scope.
// To be used when I2C is accessed outside of the regular task handling,
// as that can happen while a plugin is still using its own I2C bus/channel.
// For example when parsing a [ReadEE#<slot>] variable for a display.
class I2C_selection_guard {
public:

  I2C_selection_guard();
  ~I2C_selection_guard();

  I2C_selection_guard(const I2C_selection_guard&)            = delete;
  I2C_selection_guard& operator=(const I2C_selection_guard&) = delete;

private:

  uint32_t _clockSpeed;
  uint8_t  _i2cBus;
  #if FEATURE_I2CMULTIPLEXER
  uint8_t  _muxChannels[getI2CBusCount()];
  #endif // if FEATURE_I2CMULTIPLEXER
};

// Select the I2C bus that is configured for the PCF & MCP GPIO extenders,
// and restore the previous selection when the object goes out of scope.
// To be used when accessing PCF/MCP outside of a task, like for commands and timers.
// Does nothing when only a single I2C bus is available.
class I2C_PCFMCP_selection_guard {
public:

  I2C_PCFMCP_selection_guard();

  I2C_PCFMCP_selection_guard(const I2C_PCFMCP_selection_guard&)            = delete;
  I2C_PCFMCP_selection_guard& operator=(const I2C_PCFMCP_selection_guard&) = delete;

private:

  #if FEATURE_I2C_MULTIPLE
  const I2C_selection_guard _guard;
  #endif // if FEATURE_I2C_MULTIPLE
};
#endif
#endif // ifndef HELPERS_HARDWARE_I2C_H
