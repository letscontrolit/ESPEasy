#include "../Helpers/Hardware_device_info.h"

#ifdef ESP32C61


# include <soc/soc.h>
# include <soc/efuse_reg.h>
# include <soc/spi_reg.h>
# include <soc/spi_pins.h>
# include <soc/rtc.h>
# include <esp_chip_info.h>
# include <bootloader_common.h>


bool isFlashInterfacePin_ESPEasy(int gpio) {
  // See:
  // - https://documentation.espressif.com/esp32-c61_datasheet_en.pdf
  //
  // GPIO-14 ... 21: SPI0/1 flash and PSRAM interface (in-package or external)
  //   GPIO-14: SPICS1   PSRAM chip select 1    (see isPSRAMInterfacePin)
  //   GPIO-15: SPICS0   Flash chip select 0
  //   GPIO-16: SPIQ     Flash/PSRAM data I/O 1 (MISO)
  //   GPIO-17: SPIWP    Flash/PSRAM data I/O 2 (write protect)
  //   GPIO-18: VDD_SPI  Flash/PSRAM power supply
  //   GPIO-19: SPIHD    Flash/PSRAM data I/O 3 (hold)
  //   GPIO-20: SPICLK   Flash/PSRAM serial clock
  //   GPIO-21: SPID     Flash/PSRAM data I/O 0 (MOSI)
  // On variants with in-package flash these pins are bonded to the flash die and not exposed.
  return (gpio >= 15) && (gpio <= 21);
}

bool flashVddPinCanBeUsedAsGPIO()
{
  return false;
}

int32_t getEmbeddedFlashSize()
{
  // See: esp32c61 soc/efuse_reg.h and esptool targets/esp32c61.py
  // FLASH_CAP: EFUSE_RD_MAC_SYS2_REG[15:13]
  //   0: No embedded flash
  //   1: 4 MB (ESP32-C61F4)
  //   2: 8 MB (ESP32-C61F8)
  const uint32_t flash_cap = REG_GET_FIELD(EFUSE_RD_MAC_SYS2_REG, EFUSE_FLASH_CAP);

  switch (flash_cap) {
    case 0: return 0;
    case 1: return 4;
    case 2: return 8;
  }

  // Unknown value, thus mark as negative value
  return -1 * static_cast<int32_t>(flash_cap);
}

int32_t getEmbeddedPSRAMSize()
{
  // See: esp32c61 soc/efuse_reg.h and esptool targets/esp32c61.py
  // PSRAM_CAP: EFUSE_RD_MAC_SYS2_REG[21:19]
  //   0: No embedded PSRAM
  //   1: 2 MB (ESP32-C61..R2, e.g. ESP32-C61HR2)
  //   2: 8 MB (ESP32-C61..R8)
  const uint32_t psram_cap = REG_GET_FIELD(EFUSE_RD_MAC_SYS2_REG, EFUSE_PSRAM_CAP);

  switch (psram_cap) {
    case 0: return 0;
    case 1: return 2;
    case 2: return 8;
  }

  // Unknown value, thus mark as negative value
  return -1 * static_cast<int32_t>(psram_cap);
}

# ifndef isPSRAMInterfacePin
bool isPSRAMInterfacePin(int gpio) {
  // GPIO-14: SPICS1, chip select for PSRAM (e.g. ESP32-C61HR2)
  // The other PSRAM pins (GPIO-16 ... 21) are shared with the flash, see isFlashInterfacePin_ESPEasy
  return (gpio == 14) && FoundPSRAM();
}

# endif // ifndef isPSRAMInterfacePin


const __FlashStringHelper* getChipModel(uint32_t chip_model, uint32_t chip_revision, uint32_t pkg_version, bool single_core)
{
  if (20 == chip_model) { // ESP32-C61
    return F("ESP32-C61");
  }

  return F("Unknown");
}

#endif // ifdef ESP32C61
