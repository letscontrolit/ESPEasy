#ifndef ESPEASYCORE_ESPEASYGPIO_SMCP_H
#define ESPEASYCORE_ESPEASYGPIO_SMCP_H

#include "../../ESPEasy_common.h"

#ifdef USES_P192

// MCP23S17 (SPI) direct I/O.
// Register layout is equal to the MCP23017 (I2C), registers for bank B are at the address for bank A + 1
// All (max. 8) chips share a single CS pin, and are selected by their hardware address (A2..A0), called 'unit' here.
// Port numbering is the same as for MCP23017: 1..128, 16 ports per unit.

# define MCP23S17_IODIRA    0x00 // I/O direction register A
# define MCP23S17_IOCON     0x0A // Configuration register
# define MCP23S17_GPPUA     0x0C // Pull-up resistor register A
# define MCP23S17_GPIOA     0x12 // General purpose I/O port register A
# define MCP23S17_OLATA     0x14 // Output latch register A

# define MCP23S17_MAX_UNITS 8

// Set the configured CS pin to its inactive state.
// Must be called before any other device on the SPI bus is accessed.
void   GPIO_SMCP_initCS();

// All functions returning a bool will return false when the chip can't be accessed
bool   GPIO_SMCP_ReadRegister(uint8_t  unit,
                              uint8_t  regAddr,
                              uint8_t& value);
bool   GPIO_SMCP_WriteRegister(uint8_t unit,
                               uint8_t regAddr,
                               uint8_t value);

// Returns 0/1, or -1 when offline
int8_t GPIO_SMCP_Read(int port);
bool   GPIO_SMCP_Write(int     port,
                       uint8_t value);

bool   setSMCPInputAndPullupMode(int  port,
                                 bool enablePullUp);
bool   setSMCPOutputMode(int port);

#endif // ifdef USES_P192
#endif // ifndef ESPEASYCORE_ESPEASYGPIO_SMCP_H
