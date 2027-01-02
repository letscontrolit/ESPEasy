#include "../ESPEasyCore/ESPEasyGPIO_SMCP.h"

#ifdef USES_P192

# include "../DataStructs/PinMode.h"
# include "../ESPEasyCore/ESPEasyGPIO.h"
# include "../ESPEasyCore/ESPEasy_Log.h"
# include "../Globals/Settings.h"
# include "../Helpers/Hardware_GPIO.h"
# include "../Helpers/Hardware_SPI.h"
# include "../Helpers/StringConverter.h"

# include <GPIO_Direct_Access.h>
# include <SPI.h>

# define MCP23S17_OPCODE       0x40    // Fixed part of the opcode, bit 1..3 = hardware address, bit 0 = R/W
# define MCP23S17_OPCODE_READ  0x01
# define MCP23S17_IOCON_HAEN   0x08    // Hardware address enable, all other options at their default
# define MCP23S17_SPI_CLOCK    4000000 // Chip supports max. 10 MHz

static int8_t smcp_initialized_cs = -1;

void GPIO_SMCP_initCS() {
  const int8_t cs = Settings.getSPI_CS_pin_MCP();

  if (validGpio(cs)) {
    DIRECT_pinWrite(cs, HIGH); // Set level before enabling output, to avoid a glitch

    // Need pinMode() here, as DIRECT_PINMODE_OUTPUT() on ESP32 only enables the output, but doesn't select the GPIO function of the pin,
    // required for pins having another function after boot, like the JTAG pins (12..15 on ESP32 classic)
    pinMode(cs, OUTPUT);
    DIRECT_pinWrite(cs, HIGH);
  }
  smcp_initialized_cs = cs;
}

// Transfer a single register, no checks if the chip is available
static bool SMCP_transfer(uint8_t unit, uint8_t regAddr, uint8_t& value, bool read) {
  const uint8_t spi_bus = Settings.getSPIBusForMCP();
  const int8_t  cs      = Settings.getSPI_CS_pin_MCP();

  if ((unit >= MCP23S17_MAX_UNITS) || !validGpio(cs) || !Settings.isSPI_valid(spi_bus)) {
    return false;
  }
  SPIClass *spi = getSPI(spi_bus);

  if (nullptr == spi) {
    return false;
  }

  if (smcp_initialized_cs != cs) { // Settings changed
    GPIO_SMCP_initCS();
  }

  spi->beginTransaction(SPISettings(MCP23S17_SPI_CLOCK, MSBFIRST, SPI_MODE0));
  DIRECT_pinWrite(cs, LOW);
  spi->transfer(static_cast<uint8_t>(MCP23S17_OPCODE | (unit << 1) | (read ? MCP23S17_OPCODE_READ : 0)));
  spi->transfer(regAddr);
  const uint8_t received = spi->transfer(static_cast<uint8_t>(read ? 0 : value));

  DIRECT_pinWrite(cs, HIGH);
  spi->endTransaction();

  if (read) {
    value = received;
  }
  return true;
}

// SPI has no ACK, so check for the expected content of the IOCON register to determine if the chip is available.
// A missing chip will return 0x00 or 0xFF, a chip that has been reset (power dip) will return 0x00.
static bool SMCP_checkUnit(uint8_t unit) {
  uint8_t iocon{};

  if (!SMCP_transfer(unit, MCP23S17_IOCON, iocon, true)) {
    return false;
  }

  if (MCP23S17_IOCON_HAEN == iocon) {
    return true;
  }

  // Hardware addressing is disabled after a reset of the chip.
  // Send to all addresses, as the address pins may, or may not, be taken into account while HAEN is not yet set.
  for (uint8_t i = 0; i < MCP23S17_MAX_UNITS; ++i) {
    uint8_t haen = MCP23S17_IOCON_HAEN;
    SMCP_transfer(i, MCP23S17_IOCON, haen, false);
  }

  iocon = 0;

  if (SMCP_transfer(unit, MCP23S17_IOCON, iocon, true) && (MCP23S17_IOCON_HAEN == iocon)) {
    addLog(LOG_LEVEL_INFO, strformat(F("SMCP : MCP23S17 address %d initialized"), unit));
    return true;
  }
  return false;
}

bool GPIO_SMCP_ReadRegister(uint8_t unit, uint8_t regAddr, uint8_t& value) {
  return SMCP_checkUnit(unit) && SMCP_transfer(unit, regAddr, value, true);
}

bool GPIO_SMCP_WriteRegister(uint8_t unit, uint8_t regAddr, uint8_t value) {
  return SMCP_checkUnit(unit) && SMCP_transfer(unit, regAddr, value, false);
}

// Update the bit for a port, regAddrA is the register address for bank A
static bool SMCP_updateBit(int port, uint8_t regAddrA, bool state) {
  if (!checkValidPortRange(PLUGIN_SMCP, port)) {
    return false;
  }
  const uint8_t pin     = port - 1;
  const uint8_t unit    = pin / 16;
  const uint8_t regAddr = regAddrA + ((pin / 8) % 2);
  uint8_t value{};

  if (!GPIO_SMCP_ReadRegister(unit, regAddr, value)) {
    return false;
  }
  const uint8_t previous = value;

  bitWrite(value, pin % 8, state ? 1 : 0);

  return (previous == value) || GPIO_SMCP_WriteRegister(unit, regAddr, value);
}

int8_t GPIO_SMCP_Read(int port) {
  if (checkValidPortRange(PLUGIN_SMCP, port)) {
    const uint8_t pin = port - 1;
    uint8_t value{};

    if (GPIO_SMCP_ReadRegister(pin / 16, MCP23S17_GPIOA + ((pin / 8) % 2), value)) {
      return bitRead(value, pin % 8);
    }
  }
  return -1;
}

bool GPIO_SMCP_Write(int port, uint8_t value) {
  // Set the output latch before changing to output, to avoid a glitch
  return SMCP_updateBit(port, MCP23S17_OLATA, value != 0) &&
         setSMCPOutputMode(port);
}

bool setSMCPInputAndPullupMode(int port, bool enablePullUp) {
  return SMCP_updateBit(port, MCP23S17_IODIRA, true) &&
         SMCP_updateBit(port, MCP23S17_GPPUA, enablePullUp);
}

bool setSMCPOutputMode(int port) {
  return SMCP_updateBit(port, MCP23S17_IODIRA, false);
}

#endif // ifdef USES_P192
