#include "../Helpers/Dallas1WireHelper.h"

#if FEATURE_DALLAS_HELPER

# include "../../_Plugin_Helper.h"
# include "../ESPEasyCore/ESPEasy_Log.h"
# include "../Helpers/ESPEasy_Storage.h"
# include "../Helpers/Misc.h"

# include "../WebServer/JSON.h"


// For timings, see table 1:
// https://www.analog.com/en/resources/technical-articles/1wire-communication-with-a-microchip-picmicro-microcontroller.html

// DEBUG code using logic analyzer for timings
// #define DEBUG_LOGIC_ANALYZER_PIN  27
// #define DEBUG_LOGIC_ANALYZER_PIN_ERROR  26


// Macros to perform direct access on GPIOs
// Macros written by Paul Stoffregen
// See: https://github.com/PaulStoffregen/OneWire/blob/master/util/
# include <GPIO_Direct_Access.h>


// ESP8266 does work fine without the IRAM attribute
// But ESP32 may benefit from having the code always loaded in RAM.
# ifdef ESP8266
#  define DALLAS_IRAM_ATTR
# endif // ifdef ESP8266
# ifdef ESP32

// noinline: GCC inlines a function with a single caller into that caller.
// (e.g. Dallas_read_bit_ISR, as LTO is enabled for ESP32 builds)
// The timing critical code would then run from flash, as the caller is not in IRAM.
#  define DALLAS_IRAM_ATTR IRAM_ATTR __attribute__((noinline))
# endif // ifdef ESP32


# ifndef DALLAS_RETRIES

// Reset may fail if a
#  define DALLAS_RETRIES 3
# endif // ifndef DALLAS_RETRIES

# include <vector>

unsigned char ROM_NO[8]{ 0 };
uint8_t LastDiscrepancy{};
uint8_t LastFamilyDiscrepancy{};
bool    LastDeviceFlag{};

int32_t usec_release{};
int32_t presence_start{};
int32_t presence_end{};

static void DALLAS_IRAM_ATTR Dallas_pinModeInput(uint32_t gpio_pin_rx, uint32_t gpio_pin_tx)
{
  if (gpio_pin_rx == gpio_pin_tx) {
    // let pin float, pull up will raise level
# ifdef ESP8266

    // We're running out of IRAM on ESP8266
    DIRECT_PINMODE_INPUT(gpio_pin_rx);
# else // ifdef ESP8266
    DIRECT_PINMODE_INPUT_ISR(gpio_pin_rx);
# endif // ifdef ESP8266
  } else {
    DIRECT_pinWrite_ISR(gpio_pin_tx, 1);
  }
}

static void DALLAS_IRAM_ATTR Dallas_pinWrite(uint32_t gpio_pin_rx, uint32_t gpio_pin_tx, bool pinstate)
{
  DIRECT_pinWrite_ISR(gpio_pin_tx, pinstate);

  if (gpio_pin_rx == gpio_pin_tx) {
# ifdef ESP8266

    // We're running out of IRAM on ESP8266
    DIRECT_PINMODE_OUTPUT(gpio_pin_rx);
# else // ifdef ESP8266
    DIRECT_PINMODE_OUTPUT_ISR(gpio_pin_rx);
# endif // ifdef ESP8266
  }
}

inline bool Dallas_waitForPinState(int8_t gpio_pin_rx, uint32_t start_usec, int32_t timeout_usec, uint32_t newState)
{
  return DIRECT_measureWaitForPinState_ISR(gpio_pin_rx, start_usec, timeout_usec, newState) >= 0;
}

# define Dallas_pinLow   Dallas_pinWrite(gpio_pin_rx, gpio_pin_tx, false)
# define Dallas_pinHigh  Dallas_pinWrite(gpio_pin_rx, gpio_pin_tx, true)
# define Dallas_pinInput Dallas_pinModeInput(gpio_pin_rx, gpio_pin_tx)

// # define Dallas_waitForPinLow(P, S, T) Dallas_waitForPinState(P, S, T, 0)
# define Dallas_waitForPinHigh(P, S, T) Dallas_waitForPinState(P, S, T, 1)
# define Dallas_measureWaitForPinLow(P, S, T) DIRECT_measureWaitForPinState_ISR(P, S, T, 0)
# define Dallas_measureWaitForPinHigh(P, S, T) DIRECT_measureWaitForPinState_ISR(P, S, T, 1)

int Dallas_measure_rise_time(int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  int res   = 15; // Duration of minimal pulse length from sensor
  int retry = 5;

  while (--retry && res > 1) {
    // No need to check for rise time less than 1 usec
    ISR_noInterrupts();
    Dallas_pinLow;
    delayMicroseconds(1);

    const uint32_t pre_start = micros();
    Dallas_pinInput;
    const uint32_t start = micros();
    int32_t duration     = Dallas_measureWaitForPinHigh(gpio_pin_rx, start, res + 1);
    Dallas_pinHigh;
    ISR_interrupts();

    if (duration >= 0) {
      if (start != pre_start) {
        // Assume pin is set to input halfway between pre_start and start
        const int32_t diff = (pre_start - start) / 2;

        if (diff < duration) {
          duration += diff;
        }
      }

      if (duration < res) {
        res = duration;
      }
    }
    delayMicroseconds(10);
  }
  return res;
}

// References to 1-wire family codes:
// http://owfs.sourceforge.net/simple_family.html
// https://github.com/owfs/owfs-doc/wiki/1Wire-Device-List
static const __FlashStringHelper* Dallas_getModel(uint8_t family, const bool hasFixedResolution) {
  switch (family)
  {
    case 0x28: return F("DS18B20");
    case 0x3b: return hasFixedResolution ? F("MAX31826") : F("DS1825");
    case 0x22: return F("DS1822");
    case 0x10: return F("DS1820 / DS18S20");
    case 0x42: return F("DS28EA00");
    case 0x1D: return F("DS2423");  // 4k RAM with counter
    case 0x01: return F("DS1990A"); // Serial Number iButton
  }
  return F("Unknown");
}

String Dallas_format_address(const uint8_t addr[], const bool hasFixedResolution) {
  String result;

  result.reserve(40);

  for (uint8_t j = 0; j < 8; j++)
  {
    appendHexChar(addr[j], result);

    if (j < 7) { result += '-'; }
  }
  result += F(" [");
  result += Dallas_getModel(addr[0], hasFixedResolution);
  result += ']';

  return result;
}

uint64_t Dallas_addr_to_uint64(const uint8_t addr[]) {
  uint64_t tmpAddr_64 = 0;

  for (uint8_t i = 0; i < 8; ++i) {
    tmpAddr_64 <<= 8;
    tmpAddr_64  += addr[i];
  }
  return tmpAddr_64;
}

static void Dallas_uint64_to_addr(uint64_t value, uint8_t addr[]) {
  uint8_t i = 8;

  while (i > 0) {
    --i;
    addr[i] = static_cast<uint8_t>(value & 0xFF);
    value >>= 8;
  }
}

static bool Dallas_plugin(pluginID_t pluginID)
{
  constexpr pluginID_t PLUGIN_ID_P004_DALLAS_TEMP(4);
  constexpr pluginID_t PLUGIN_ID_P080_DALLAS_IBUTTON(80);
  constexpr pluginID_t PLUGIN_ID_P100_DS2423_COUNTER(100);

  return (pluginID == PLUGIN_ID_P004_DALLAS_TEMP) ||
         (pluginID == PLUGIN_ID_P080_DALLAS_IBUTTON) ||
         (pluginID == PLUGIN_ID_P100_DS2423_COUNTER);
}

/*********************************************************************************************\
*  Dallas Read bit
\*********************************************************************************************/
static uint8_t DALLAS_IRAM_ATTR Dallas_read_bit_ISR(
  int8_t    gpio_pin_rx,
  int8_t    gpio_pin_tx,
  uint32_t& start)
{
  uint8_t r = 0;

  ISR_noInterrupts();

  Dallas_pinLow;
  start = micros();

  // delayMicroseconds(1);
  // Make sure there is at least 5 usec 'low' level.
  // Minimum state by Infineon, however other brands, like Analog,
  // claim lower minimum.
  while (usecPassedSince_fast(start) < 4) {}

  // Set to 'input', state will be pulled high by pull-up resistor
  // This will take t_RC, which is typically 2 - 3 usec.
  // We have to wait upto 15 usec to see the pin be pulled up,
  // otherwise it is apparently be pulled low by the sensor
  Dallas_pinInput;

  if (Dallas_waitForPinHigh(gpio_pin_rx, start, 15 + usec_release)) {
    // Wait for max 15 usec to have a high level
    r = 1;
    Dallas_pinHigh;
  }

  ISR_interrupts();

  if (r == 0) {
    // Wait upto 60 usec to have a high level
    // Pin should be released within 15 ... 60 usec from start of read slot.
    // We must make sure we don't try to do a strong pull-up
    // while the sensor is still trying to pull-down.
    Dallas_waitForPinHigh(gpio_pin_rx, start, 60);
  }

  // Pull high again so we can support parasite mode for 1 sensor
  // Sending out a high signal level is stronger than a pull-up resistor can supply
  Dallas_pinHigh;

  return r;
}

static uint8_t Dallas_read_bit(int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  if (gpio_pin_rx == -1) { return 0; }

  if (gpio_pin_tx == -1) { return 0; }

  uint32_t start;
  const uint8_t r = Dallas_read_bit_ISR(gpio_pin_rx, gpio_pin_tx, start);

  // Recovery time, make sure we at least wait for 10 usec + RC-rise time
  delayMicroseconds(2 * usec_release + 10);

  while (usecPassedSince_fast(start) < 60) {
    // Allow for some
    // Wait for another 45 usec
    // Complete read cycle:
    // LOW: 6 usec
    // Float: 9 msec
    // Read value. Typically the sensor keeps the level low for 27 usec.
    // Wait for 55 usec => complete cycle = 6 + 9 + 55 = 70 usec.
  }
  return r;
}

/*********************************************************************************************\
*  Dallas Write bit
\*********************************************************************************************/
static void DALLAS_IRAM_ATTR Dallas_write_bit_ISR(uint8_t   v,
                                                  int8_t    gpio_pin_rx,
                                                  int8_t    gpio_pin_tx,
                                                  int32_t   low_time,
                                                  int32_t   high_time,
                                                  uint32_t& start)
{
  ISR_noInterrupts();
  start = micros();
  Dallas_pinLow;

  while (usecPassedSince_fast(start) < low_time) {
    // output remains low
  }
  start = micros();
  Dallas_pinHigh;
  ISR_interrupts();
}

static void Dallas_write_bit(uint8_t v, int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  if (gpio_pin_tx == -1) { return; }

  // Determine times in usec for high and low
  // write 1: low 6 usec, high 64 usec  (no less than 6 usec low, or else scanning will no longer work)
  // write 0: low 60 usec, high 20 usec
  // High time is based on the recovery time, which is detected during reset
  const int32_t low_time  = (v & 1) ? 7 : 60;
  const int32_t high_time = (v & 1) ? (40 + usec_release) : (2 * usec_release + 20); // Recovery time
  uint32_t start          = 0;

  Dallas_write_bit_ISR(v, gpio_pin_rx, gpio_pin_tx, low_time, high_time, start);

  // Minimum Recovery time
  delayMicroseconds(10);

  while (usecPassedSince_fast(start) <  high_time) {
    // output remains high
  }
}

/*********************************************************************************************\
*  Dallas Write byte
\*********************************************************************************************/
static void Dallas_write(uint8_t ByteToWrite, int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  uint8_t bitMask;

  Dallas_pinHigh;

# ifdef DEBUG_LOGIC_ANALYZER_PIN

  // DEBUG code using logic analyzer for timings
  DIRECT_pinWrite(DEBUG_LOGIC_ANALYZER_PIN, 1);
# endif // ifdef DEBUG_LOGIC_ANALYZER_PIN

  for (bitMask = 0x01; bitMask; bitMask <<= 1) {
    Dallas_write_bit((bitMask & ByteToWrite) ? 1 : 0, gpio_pin_rx, gpio_pin_tx);
  }
# ifdef DEBUG_LOGIC_ANALYZER_PIN

  // DEBUG code using logic analyzer for timings
  DIRECT_pinWrite(DEBUG_LOGIC_ANALYZER_PIN, 0);
# endif // ifdef DEBUG_LOGIC_ANALYZER_PIN
}

/*********************************************************************************************\
*  Standard function to initiate addressing a sensor.
\*********************************************************************************************/
static bool Dallas_address_ROM(const uint8_t ROM[8], int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  if (!Dallas_reset(gpio_pin_rx, gpio_pin_tx)) { return false; }
  Dallas_write(0x55, gpio_pin_rx, gpio_pin_tx); // Choose ROM

  for (uint8_t i = 0; i < 8; i++) {
    Dallas_write(ROM[i], gpio_pin_rx, gpio_pin_tx);
  }
  return true;
}

// read power supply
# ifndef LIMIT_BUILD_SIZE

static bool Dallas_is_parasite(const uint8_t ROM[8], int8_t gpio_pin_rx, int8_t gpio_pin_tx, bool& isParasitePowered)
{
  if (!Dallas_address_ROM(ROM, gpio_pin_rx, gpio_pin_tx)) {
    return false;
  }
  Dallas_write(0xB4, gpio_pin_rx, gpio_pin_tx); // read power supply
  isParasitePowered = !Dallas_read_bit(gpio_pin_rx, gpio_pin_tx);
  return isParasitePowered;
}

# endif // ifndef LIMIT_BUILD_SIZE

void Dallas_addr_selector_webform_load(taskIndex_t TaskIndex, int8_t gpio_pin_rx, int8_t gpio_pin_tx, uint8_t nrVariables) {
  if ((gpio_pin_rx == -1) ||
      (gpio_pin_tx == -1) ||
      !validTaskIndex(TaskIndex)) {
    return;
  }

  if (nrVariables >= VARS_PER_TASK) {
    nrVariables = VARS_PER_TASK;
  }

  // find all suitable devices
  std::vector<uint64_t> scan_res;
  std::vector<bool> fixed_res;

  for (uint8_t attempt = 0; attempt < DALLAS_RETRIES && scan_res.size() == 0; ++attempt)
  {
    Dallas_reset_search();
    uint8_t tmpAddress[8]{};

    while (Dallas_search(tmpAddress, gpio_pin_rx, gpio_pin_tx))
    {
      scan_res.push_back(Dallas_addr_to_uint64(tmpAddress));
      bool hasFixedResolution = false;
      Dallas_getResolution(tmpAddress, gpio_pin_rx, gpio_pin_tx, hasFixedResolution);
      fixed_res.push_back(hasFixedResolution);
    }

    if (scan_res.size() == 0) {
      delay(5);
    }
  }

  std::map<uint64_t, String> addr_task_map;

  for (taskIndex_t task = 0; validTaskIndex(task); ++task) {
    if (Dallas_plugin(Settings.getPluginID_for_task(task))) {
      uint8_t tmpAddress[8] = { 0 };

      const uint8_t valueCount = getValueCountForTask(task);

      for (uint8_t var_index = 0; var_index < valueCount; ++var_index) {
        Dallas_plugin_get_addr(tmpAddress, task, var_index);
        uint64_t tmpAddr_64 = Dallas_addr_to_uint64(tmpAddress);

        if (tmpAddr_64 != 0) {
          addr_task_map.emplace(
            std::make_pair(
              tmpAddr_64,
              strformat(
                F(" (task %d [%s#%s])")
                , task + 1
                , getTaskDeviceName(task).c_str()
                , Cache.getTaskDeviceValueName(task, var_index).c_str())
              ));
        }
      }
    }
  }


  for (uint8_t var_index = 0; var_index < nrVariables; ++var_index) {
    String rowLabel = F("Device Address");

    if (nrVariables > 1) {
      rowLabel += ' ';
      rowLabel += (var_index + 1);
    }
    addRowLabel(rowLabel);
    addSelector_Head(concat(F("dallas_addr"), static_cast<int>(var_index)));
    addSelector_Item(F("- None -"), 0, false); // Empty choice


    // get currently saved address
    uint64_t saved_addr64{};
    {
      uint8_t savedAddress[8];
      Dallas_plugin_get_addr(savedAddress, TaskIndex, var_index); // Need to fetch only once?
      saved_addr64 = Dallas_addr_to_uint64(savedAddress);
    }

    for (uint8_t index = 0; index < scan_res.size(); ++index) {
      const uint64_t scan_addr = scan_res[index];
      uint8_t tmpAddress[8]{};
      Dallas_uint64_to_addr(scan_addr, tmpAddress);

      String option;
# ifndef LIMIT_BUILD_SIZE
      bool parasitePowered = false;
      Dallas_is_parasite(tmpAddress, gpio_pin_rx, gpio_pin_tx, parasitePowered);

      if (parasitePowered) {
        option += F("[P] ");
      }
# endif // ifndef LIMIT_BUILD_SIZE
      option += Dallas_format_address(tmpAddress, fixed_res[index]);
      auto it = addr_task_map.find(scan_addr);

      if (it != addr_task_map.end()) {
        option += it->second;
      }

      const bool selected = scan_addr == saved_addr64;
      addSelector_Item_index64(option, scan_addr, selected);
    }
    addSelector_Foot();
  }
}

# ifndef LIMIT_BUILD_SIZE

void Dallas_show_sensor_stats_webform_load(const Dallas_SensorData& sensor_data)
{
  if (sensor_data.addr == 0) {
    return;
  }
  addRowLabel(F("Address"));
  addHtml(sensor_data.get_formatted_address());

  addRowLabel(F("Resolution"));
  addHtmlInt(sensor_data.actual_res);

  if (sensor_data.fixed_resolution) {
    addHtml(F(" (fixed)"));
  }

  addRowLabel(F("Parasite Powered"));
  addHtml(jsonBool(sensor_data.parasitePowered));

  if (sensor_data.parasitePowered) {
    addHtml(F("&nbsp;"));
    addEnabled(false);
    addHtml(F("&nbsp;Unsupported!"));
  }

  addRowLabel(F("Read Success"));
  addHtmlInt(sensor_data.read_success);

  addRowLabel(F("Sensor No Reply"));
  addHtmlInt(sensor_data.start_read_failed);

  addRowLabel(F("Sensor Power Lost"));
  addHtmlInt(sensor_data.sensor_power_on_reset);

  addRowLabel(F("Read CRC error"));
  addHtmlInt(sensor_data.read_CRC);

  addRowLabel(F("Read Retry"));
  addHtmlInt(sensor_data.read_retry);

  addRowLabel(F("Read Failed"));
  addHtmlInt(sensor_data.read_failed);
}

# endif // ifndef LIMIT_BUILD_SIZE

static void Dallas_plugin_set_addr(uint8_t addr[], taskIndex_t TaskIndex, uint8_t var_index)
{
  if (var_index >= 4) {
    return;
  }
  LoadTaskSettings(TaskIndex);
  const uint32_t mask = ~(0xFF << (var_index * 8));

  for (uint8_t x = 0; x < 8; x++) {
    uint32_t value = (uint32_t)ExtraTaskSettings.TaskDevicePluginConfigLong[x];
    value                                          &= mask;
    value                                          += (static_cast<uint32_t>(addr[x]) << (var_index * 8));
    ExtraTaskSettings.TaskDevicePluginConfigLong[x] = (int32_t)value;
  }
  Cache.updateExtraTaskSettingsCache();
}

void Dallas_addr_selector_webform_save(taskIndex_t TaskIndex, int8_t gpio_pin_rx, int8_t gpio_pin_tx, uint8_t nrVariables)
{
  if ((gpio_pin_rx == -1) ||
      (gpio_pin_tx == -1) ||
      !validTaskIndex(TaskIndex)) {
    return;
  }

  if (nrVariables >= VARS_PER_TASK) {
    nrVariables = VARS_PER_TASK;
  }

  uint8_t addr[8]{};

  for (uint8_t var_index = 0; var_index < nrVariables; ++var_index) {
    const uint64_t selection = getFormItemUInt64(concat(F("dallas_addr"), static_cast<int>(var_index)), 0);

    if (selection != 0) {
      Dallas_uint64_to_addr(selection, addr);
      Dallas_plugin_set_addr(addr, TaskIndex, var_index);
    }
  }
}

void Dallas_plugin_get_addr(uint8_t addr[], taskIndex_t TaskIndex, uint8_t var_index)
{
  if (var_index >= 4) {
    return;
  }

  for (uint8_t x = 0; x < 8; x++) {
    uint32_t value = (uint32_t)Cache.getTaskDevicePluginConfigLong(TaskIndex, x);
    addr[x] = static_cast<uint8_t>((value >> (var_index * 8)) & 0xFF);
  }
}

/*********************************************************************************************\
   Dallas Scan bus
\*********************************************************************************************/
uint8_t Dallas_scan(uint8_t getDeviceROM, uint8_t *ROM, int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  uint8_t tmpaddr[8];
  uint8_t devCount = 0;

  Dallas_reset_search();

  while (Dallas_search(tmpaddr, gpio_pin_rx, gpio_pin_tx))
  {
    if (getDeviceROM == devCount) {
      for (uint8_t  i = 0; i < 8; i++) {
        ROM[i] = tmpaddr[i];
      }
    }
    devCount++;
  }
  return devCount;
}

/*
   void Dallas_startConversion(const uint8_t ROM[8], int8_t gpio_pin_rx, int8_t gpio_pin_tx)
   {
   Dallas_reset(gpio_pin_rx, gpio_pin_tx);
   Dallas_write(0x55, gpio_pin_rx, gpio_pin_tx); // Choose ROM

   for (uint8_t i = 0; i < 8; i++) {
    Dallas_write(ROM[i], gpio_pin_rx, gpio_pin_tx);
   }
   Dallas_write(0x44, gpio_pin_rx, gpio_pin_tx);
   }
 */

/*********************************************************************************************\
*  Dallas Read byte
\*********************************************************************************************/
static uint8_t Dallas_read(int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  uint8_t bitMask;
  uint8_t r = 0;

  for (bitMask = 0x01; bitMask; bitMask <<= 1) {
    if (Dallas_read_bit(gpio_pin_rx, gpio_pin_tx)) {
      r |= bitMask;
    }
  }

  return r;
}

/*********************************************************************************************\
*  Dallas Calculate CRC8 and compare it of addr[0-7] and compares it to addr[8]
*  All zeros (data line stuck low) has a matching CRC, but is never valid scratchpad data
\*********************************************************************************************/
static bool Dallas_crc8(const uint8_t *addr)
{
  uint8_t crc     = 0;
  uint8_t len     = 8;
  bool    allZero = true;

  while (len--)
  {
    uint8_t inbyte = *addr++; // from 0 to 7

    if (inbyte != 0) { allZero = false; }

    for (uint8_t i = 8; i; i--)
    {
      uint8_t mix = (crc ^ inbyte) & 0x01;
      crc >>= 1;

      if (mix) { crc ^= 0x8C; }
      inbyte >>= 1;
    }
  }
  return !allZero && crc == *addr; // addr 8
}

/*********************************************************************************************\
*  Dallas Calculate CRC16
\*********************************************************************************************/
# ifdef USES_P100

static uint16_t Dallas_crc16(const uint8_t *input, uint16_t len, uint16_t crc)
{
  static const uint8_t oddparity[16] =
  { 0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0 };

  for (uint16_t i = 0; i < len; i++) {
    // Even though we're just copying a byte from the input,
    // we'll be doing 16-bit computation with it.
    uint16_t cdata = input[i];
    cdata = (cdata ^ crc) & 0xff;
    crc >>= 8;

    if (oddparity[cdata & 0x0F] ^ oddparity[cdata >> 4]) {
      crc ^= 0xC001;
    }

    cdata <<= 6;
    crc    ^= cdata;
    cdata <<= 1;
    crc    ^= cdata;
  }

  return crc;
}

# endif // ifdef USES_P100

/*********************************************************************************************\
*  Dallas Read temperature from scratchpad
\*********************************************************************************************/
enum class Dallas_read_result {
  OK,
  NoReply,
  CRCerr,
  PowerOnResetValue

};

static Dallas_read_result Dallas_readTemp(const uint8_t ROM[8], float *value, int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  int16_t DSTemp;
  uint8_t ScratchPad[12]{};

  if (!Dallas_address_ROM(ROM, gpio_pin_rx, gpio_pin_tx)) {
    return Dallas_read_result::NoReply;
  }
  Dallas_write(0xBE, gpio_pin_rx, gpio_pin_tx); // Read scratchpad

  for (uint8_t i = 0; i < 9; i++) {             // read 9 bytes
    ScratchPad[i] = Dallas_read(gpio_pin_rx, gpio_pin_tx);
  }

  bool crc_ok = Dallas_crc8(ScratchPad);

  # ifndef BUILD_NO_DEBUG

  if (loglevelActiveFor(LOG_LEVEL_DEBUG)) {
    String log = F("DS: SP: ");

    for (uint8_t x = 0; x < 9; x++)
    {
      if (x != 0) {
        log += ',';
      }
      log += formatToHex(ScratchPad[x], 2);
    }

    if (crc_ok) {
      log += F(",OK");
    } else {
      log += F(",ERR");
    }

  #  ifndef LIMIT_BUILD_SIZE
    bool isParasitePowered = false;

    //    Dallas_is_parasite(ROM, gpio_pin_rx, gpio_pin_tx, isParasitePowered);

    if (isParasitePowered) {
      log += F(",P");
    }
  #  endif // ifndef LIMIT_BUILD_SIZE
    log += ',';
    log += ll2String(usec_release, DEC);
    log += ',';
    log += ll2String(presence_start, DEC);
    log += ',';
    log += ll2String(presence_end, DEC);
    addLogMove(LOG_LEVEL_DEBUG, log);
  }
  # endif // ifndef BUILD_NO_DEBUG

  if (!crc_ok)
  {
# ifdef DEBUG_LOGIC_ANALYZER_PIN_ERROR

    // Toggle the CRC error pin to make it better visible in the logic analyzer trace
    static bool error_pin_toggle = false;
    error_pin_toggle = !error_pin_toggle;
    DIRECT_pinWrite(DEBUG_LOGIC_ANALYZER_PIN_ERROR, error_pin_toggle ? 1 : 0);
# endif // ifdef DEBUG_LOGIC_ANALYZER_PIN_ERROR


    *value = 0;
    return Dallas_read_result::CRCerr;
  }

  if ((ROM[0] == 0x28)     // DS18B20
      || (ROM[0] == 0x3b)  // DS1825
      || (ROM[0] == 0x22)  // DS1822
      || (ROM[0] == 0x42)) // DS28EA00
  {
    // TODO TD-er: Use getUint16FromLittleEndianByteStream
    DSTemp = (ScratchPad[1] << 8) + ScratchPad[0];

    if (DSTemp == 0x550) { // power-on reset value
      *value = 0;
      return Dallas_read_result::PowerOnResetValue;
    }
    *value = (float(DSTemp) * 0.0625f);
  }
  else if (ROM[0] == 0x10)       // DS1820 DS18S20
  {
    if (ScratchPad[0] == 0xaa) { // power-on reset value
      return Dallas_read_result::PowerOnResetValue;
    }

    if (ScratchPad[7] == 0) { // Count per degree C is never 0, avoid division by zero
      *value = 0;
      return Dallas_read_result::CRCerr;
    }
    DSTemp = (ScratchPad[1] << 11) | ScratchPad[0] << 3;
    DSTemp = ((DSTemp & 0xfff0) << 3) - 16 +
             (((ScratchPad[7] - ScratchPad[6]) << 7) / ScratchPad[7]);
    *value = float(DSTemp) * 0.0078125f;
  }
  return Dallas_read_result::OK;
}

# ifdef USES_P080

bool Dallas_readiButton(const uint8_t addr[8], int8_t gpio_pin_rx, int8_t gpio_pin_tx, int8_t lastState)
{
  // maybe this is needed to trigger the reading
  //    uint8_t ScratchPad[12];

  Dallas_reset(gpio_pin_rx, gpio_pin_tx);
  Dallas_write(0x55, gpio_pin_rx, gpio_pin_tx); // Choose ROM

  for (uint8_t i = 0; i < 8; i++) {
    Dallas_write(addr[i], gpio_pin_rx, gpio_pin_tx);
  }

  Dallas_write(0xBE, gpio_pin_rx, gpio_pin_tx); // Read scratchpad

  //    for (uint8_t i = 0; i < 9; i++) // read 9 bytes
  //        ScratchPad[i] = Dallas_read();
  // end maybe this is needed to trigger the reading

  uint8_t tmpaddr[8];
  bool    found = false;

  String log;

  if (loglevelActiveFor(LOG_LEVEL_INFO)) {
    log  = F("DS   : iButton searching for address: ");
    log += Dallas_format_address(addr);
    log += F(" found: ");
  }
  Dallas_reset_search();

  while (Dallas_search(tmpaddr, gpio_pin_rx, gpio_pin_tx))
  {
    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      log += Dallas_format_address(tmpaddr);
      log += ',';
    }

    if (memcmp(addr, tmpaddr, 8) == 0)
    {
      if (loglevelActiveFor(LOG_LEVEL_INFO)) {
        log += F("Success. Button was found");
      }
      found = true;
    }
  }

  if ((-1 == lastState) || (lastState != found)) {
    addLogMove(LOG_LEVEL_INFO, log);
  }
  return found;
}

# endif // ifdef USES_P080

/*********************************************************************************************\
   Dallas read DS2423 counter
   Taken from https://github.com/jbechter/arduino-onewire-DS2423
\*********************************************************************************************/
# ifdef USES_P100
#  define DS2423_READ_MEMORY_COMMAND 0xa5
#  define DS2423_PAGE_ONE 0xc0
#  define DS2423_PAGE_TWO 0xe0

bool Dallas_readCounter(const uint8_t ROM[8], float *value, int8_t gpio_pin_rx, int8_t gpio_pin_tx, uint8_t counter)
{
  uint8_t data[45];

  data[0] = DS2423_READ_MEMORY_COMMAND;
  data[1] = (counter == 0 ? DS2423_PAGE_ONE : DS2423_PAGE_TWO);
  data[2] = 0x01;

  if (!Dallas_address_ROM(ROM, gpio_pin_rx, gpio_pin_tx)) {
    return false;
  }

  Dallas_write(data[0], gpio_pin_rx, gpio_pin_tx);
  Dallas_write(data[1], gpio_pin_rx, gpio_pin_tx);
  Dallas_write(data[2], gpio_pin_rx, gpio_pin_tx);

  for (int j = 3; j < 45; j++) {
    data[j] = Dallas_read(gpio_pin_rx, gpio_pin_tx);
  }

  Dallas_reset(gpio_pin_rx, gpio_pin_tx);

  uint32_t count = (uint32_t)data[38];

  for (int j = 37; j >= 35; j--) {
    count = (count << 8) + (uint32_t)data[j];
  }

  uint16_t crc            = Dallas_crc16(data, 43, 0);
  const uint8_t *crcBytes = reinterpret_cast<const uint8_t *>(&crc);
  uint8_t crcLo           = ~data[43];
  uint8_t crcHi           = ~data[44];
  bool    error           = (crcLo != crcBytes[0]) || (crcHi != crcBytes[1]);

  if (!error)
  {
    *value = count;
    return true;
  }
  else
  {
    *value = 0;
    return false;
  }
}

# endif // ifdef USES_P100

/*********************************************************************************************\
* Dallas Check for MAX31826 fixed 12 bit resolution, see datasheet page 9 'Memory'
\*********************************************************************************************/
static bool Dallas_check_hasFixedResolution(const uint8_t ROM[8], const uint8_t ScratchPad[12]) {
  return (0x3B == ROM[0]) &&        // MAX31826: Family code 0x3B
         (0xFF == ScratchPad[2]) && // All 1s
         (0xFF == ScratchPad[3]) &&
         (0xFF == ScratchPad[5]) &&
         (0xFF == ScratchPad[6]) &&
         (0xFF == ScratchPad[7]) &&
         (0xF0 == (ScratchPad[4] & 0xF0)); // Ignore lower 4 bits used for 'Location'
}

/*********************************************************************************************\
* Dallas Get Resolution
\*********************************************************************************************/
uint8_t Dallas_getResolution(const uint8_t ROM[8], int8_t gpio_pin_rx, int8_t gpio_pin_tx) {
  bool hasFixedResolution; // Ignored

  return Dallas_getResolution(ROM, gpio_pin_rx, gpio_pin_tx, hasFixedResolution);
}

uint8_t Dallas_getResolution(const uint8_t ROM[8], int8_t gpio_pin_rx, int8_t gpio_pin_tx, bool& hasFixedResolution)
{
  // DS1820 and DS18S20 have no resolution configuration register
  if (ROM[0] == 0x10) { return 12; }

  uint8_t ScratchPad[12];

  if (!Dallas_address_ROM(ROM, gpio_pin_rx, gpio_pin_tx)) {
    return 0;
  }
  Dallas_write(0xBE, gpio_pin_rx, gpio_pin_tx); // Read scratchpad

  for (uint8_t i = 0; i < 9; i++) {             // read 9 bytes
    ScratchPad[i] = Dallas_read(gpio_pin_rx, gpio_pin_tx);
  }

  if (Dallas_crc8(ScratchPad)) {
    if (Dallas_check_hasFixedResolution(ROM, ScratchPad)) {
      hasFixedResolution = true;
      return 12;
    }

    switch (ScratchPad[4])
    {
      case 0x7F: // 12 bit
        return 12;

      case 0x5F: // 11 bit
        return 11;

      case 0x3F: // 10 bit
        return 10;

      case 0x1F: //  9 bit
      default:
        return 9;
    }
  }
  return 0;
}

/*********************************************************************************************\
* Dallas Set Resolution
\*********************************************************************************************/
bool Dallas_setResolution(const uint8_t ROM[8], uint8_t res, int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  // DS1820 and DS18S20 have no resolution configuration register
  if (ROM[0] == 0x10) { return true; }

  uint8_t ScratchPad[12];

  if (!Dallas_address_ROM(ROM, gpio_pin_rx, gpio_pin_tx)) {
    return false;
  }
  Dallas_write(0xBE, gpio_pin_rx, gpio_pin_tx); // Read scratchpad

  for (uint8_t i = 0; i < 9; i++) {             // read 9 bytes
    ScratchPad[i] = Dallas_read(gpio_pin_rx, gpio_pin_tx);
  }

  if (!Dallas_crc8(ScratchPad)) {
    addLog(LOG_LEVEL_ERROR, F("DS   : Cannot set resolution"));
    return false;
  }
  else
  {
    if (Dallas_check_hasFixedResolution(ROM, ScratchPad)) {
      return true; // Can't change a fixed resolution
    }

    uint8_t old_configuration = ScratchPad[4];

    switch (res)
    {
      case 12:
        ScratchPad[4] = 0x7F; // 12 bits
        break;
      case 11:
        ScratchPad[4] = 0x5F; // 11 bits
        break;
      case 10:
        ScratchPad[4] = 0x3F; // 10 bits
        break;
      case 9:
      default:
        ScratchPad[4] = 0x1F; //  9 bits
        break;
    }

    if (ScratchPad[4] == old_configuration) {
      return true;
    }

    if (!Dallas_address_ROM(ROM, gpio_pin_rx, gpio_pin_tx)) { return false; }
    Dallas_write(0x4E,          gpio_pin_rx, gpio_pin_tx); // Write to EEPROM
    Dallas_write(ScratchPad[2], gpio_pin_rx, gpio_pin_tx); // high alarm temp
    Dallas_write(ScratchPad[3], gpio_pin_rx, gpio_pin_tx); // low alarm temp
    Dallas_write(ScratchPad[4], gpio_pin_rx, gpio_pin_tx); // configuration register

    if (!Dallas_address_ROM(ROM, gpio_pin_rx, gpio_pin_tx)) { return false; }

    // save the newly written values to eeprom
    Dallas_write(0x48, gpio_pin_rx, gpio_pin_tx);
    delay(100);  // <--- added 20ms delay to allow 10ms int32_t EEPROM write operation (as specified by datasheet)
    Dallas_reset(gpio_pin_rx, gpio_pin_tx);

    return true; // new value set
  }
}

/*********************************************************************************************\
*  Dallas Reset
\*********************************************************************************************/
uint8_t Dallas_reset(int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  for (uint8_t attempt = 0; attempt < DALLAS_RETRIES; ++attempt) {
    presence_start = 0;
    presence_end   = 0;

    // Keep track of usec_release as it is an indicator for the recovery time
    // Only call ISR_noInterrupts(); after this Dallas_measure_rise_time as it also disables interrupts.
    usec_release = Dallas_measure_rise_time(gpio_pin_rx, gpio_pin_tx);
    delayMicroseconds(10);

    ISR_noInterrupts();

# ifdef DEBUG_LOGIC_ANALYZER_PIN

    // DEBUG code using logic analyzer for timings
    DIRECT_pinWrite(DEBUG_LOGIC_ANALYZER_PIN, 1);
# endif // ifdef DEBUG_LOGIC_ANALYZER_PIN
    {
      Dallas_pinInput;

# ifdef DEBUG_LOGIC_ANALYZER_PIN

      // DEBUG code using logic analyzer for timings
      DIRECT_pinWrite(DEBUG_LOGIC_ANALYZER_PIN, 0);
# endif // ifdef DEBUG_LOGIC_ANALYZER_PIN

      // wait until the wire is high... just in case
      if (Dallas_waitForPinHigh(gpio_pin_rx, micros(), 250)) {
# ifdef DEBUG_LOGIC_ANALYZER_PIN

        // DEBUG code using logic analyzer for timings
        DIRECT_pinWrite(DEBUG_LOGIC_ANALYZER_PIN, 1);
# endif // ifdef DEBUG_LOGIC_ANALYZER_PIN

        // The master starts a transmission with a reset pulse,
        // which pulls the wire to 0 volts for at least 480 µs.
        // This resets communication of every slave device on the bus.
        Dallas_pinLow;

        delayMicroseconds(480); // t_RSTL 480 ... 960 usec

        // puling pin high will be very fast, so start measurement before pulling high
        const uint32_t start = micros();
        Dallas_pinHigh;

        //    digitalWrite(gpio_pin_tx, 1);
        delayMicroseconds(1);


        // Set to 'input', state will be pulled high by pull-up resistor
        // Or will be kept pulled low by sensor
        Dallas_pinInput;

# ifdef DEBUG_LOGIC_ANALYZER_PIN

        // DEBUG code using logic analyzer for timings
        DIRECT_pinWrite(DEBUG_LOGIC_ANALYZER_PIN, 0);
# endif // ifdef DEBUG_LOGIC_ANALYZER_PIN


        // After that, any slave device, if present, shows that it exists with a "presence" pulse:
        // it holds the bus low for at least 60 µs after the master releases the bus.
        // This may take about 25 usec after release for present sensors to pull the line low.
        // Sequence:
        // - Release => pin high (typ: 1 usec as it was actively pulled high by GPIO)
        // - Presence condition start (typ: 25 usec after release)
        // - Presence condition end   (minimal duration 60 usec, typ: 110 usec)
        // - Wait till 480 usec after release.

        // First check will only be to make sure the pin isn't pulled down for whatever reason
        // Since we set the pin to high, this should return immediately
        if (Dallas_waitForPinHigh(gpio_pin_rx, start, 15)) {
          // Signal fall time will be quite fast, so no correction needed
          presence_start = Dallas_measureWaitForPinLow(gpio_pin_rx, start, 60);

          if (presence_start > 15) {
            // t_PDH 15 ... 60 usec
            // t_PDL 60 ... 240 usec

            // Signal will rise only due to pull-up resistor
            // Meaning measured duration may be off by usec_release (too int32_t)
            presence_end = Dallas_measureWaitForPinHigh(gpio_pin_rx, start, 60 + 240);

            // Set the pin high, just in case we have a (single) parasitic powered sensor
            Dallas_pinHigh;

            // Enable interrupts again as soon as timing-critical section is done
            ISR_interrupts();

            const int32_t presence_duration = presence_end - presence_start;

            if ((presence_duration >= 60) && (presence_duration < (240 /* + usec_release*/))) {
              // t_RSTH = 480 usec
              const int32_t timeLeft = 480 - usecPassedSince_fast(start);

              if (timeLeft > 0) {
                delayMicroseconds(timeLeft);
              }

              return 1;
            }
          }
        }
      }

      // Set the pin high, just in case we have a (single) parasitic powered sensor
      Dallas_pinHigh;

      ISR_interrupts();
    }
    delay(1);
  }

  return 0;
}

/*********************************************************************************************\
*  Dallas Reset Search
\*********************************************************************************************/
void Dallas_reset_search()
{
  // reset the search state
  LastDiscrepancy       = 0;
  LastDeviceFlag        = false;
  LastFamilyDiscrepancy = 0;

  for (uint8_t i = 0; i < 8; i++) {
    ROM_NO[i] = 0;
  }
}

/*********************************************************************************************\
*  Dallas Search bus
\*********************************************************************************************/
uint8_t Dallas_search(uint8_t *newAddr, int8_t gpio_pin_rx, int8_t gpio_pin_tx)
{
  unsigned char search_direction;

  // initialize for search
  uint8_t id_bit_number       = 1;
  uint8_t last_zero           = 0;
  uint8_t rom_byte_number     = 0;
  unsigned char rom_byte_mask = 1;
  bool search_result          = false;

  // if the last call was not the last one
  if (!LastDeviceFlag)
  {
    // 1-Wire reset
    if (!Dallas_reset(gpio_pin_rx, gpio_pin_tx))
    {
      // reset the search
      LastDiscrepancy       = 0;
      LastDeviceFlag        = false;
      LastFamilyDiscrepancy = 0;
      return false;
    }

    // issue the search command
    Dallas_write(0xF0, gpio_pin_rx, gpio_pin_tx);

    // loop to do the search
    do
    {
      // read a bit and its complement
      const uint8_t id_bit     = Dallas_read_bit(gpio_pin_rx, gpio_pin_tx);
      const uint8_t cmp_id_bit = Dallas_read_bit(gpio_pin_rx, gpio_pin_tx);

      // check for no devices on 1-wire
      if ((id_bit == 1) && (cmp_id_bit == 1)) {
        break;
      }
      else
      {
        // all devices coupled have 0 or 1
        if (id_bit != cmp_id_bit) {
          search_direction = id_bit; // bit write value for search
        }
        else
        {
          // if this discrepancy if before the Last Discrepancy
          // on a previous next then pick the same as last time
          if (id_bit_number < LastDiscrepancy) {
            search_direction = ((ROM_NO[rom_byte_number] & rom_byte_mask) > 0);
          }
          else {
            // if equal to last pick 1, if not then pick 0
            search_direction = (id_bit_number == LastDiscrepancy);
          }

          // if 0 was picked then record its position in LastZero
          if (search_direction == 0)
          {
            last_zero = id_bit_number;

            // check for Last discrepancy in family
            if (last_zero < 9) {
              LastFamilyDiscrepancy = last_zero;
            }
          }
        }

        // set or clear the bit in the ROM byte rom_byte_number
        // with mask rom_byte_mask
        if (search_direction == 1) {
          ROM_NO[rom_byte_number] |= rom_byte_mask;
        }
        else {
          ROM_NO[rom_byte_number] &= ~rom_byte_mask;
        }

        Dallas_pinHigh;

        // serial number search direction write bit
        Dallas_write_bit(search_direction, gpio_pin_rx, gpio_pin_tx);

        // increment the byte counter id_bit_number
        // and shift the mask rom_byte_mask
        id_bit_number++;
        rom_byte_mask <<= 1;

        // if the mask is 0 then go to new SerialNum byte rom_byte_number and reset mask
        if (rom_byte_mask == 0)
        {
          rom_byte_number++;
          rom_byte_mask = 1;
        }
      }
    }
    while (rom_byte_number < 8); // loop until through all ROM bytes 0-7

    // if the search was successful then
    if (!(id_bit_number < 65))
    {
      // search successful so set LastDiscrepancy,LastDeviceFlag,search_result
      LastDiscrepancy = last_zero;

      // check for last device
      if (LastDiscrepancy == 0) {
        LastDeviceFlag = true;
      }

      search_result = true;
    }
  }

  // if no device found then reset counters so next 'search' will be like a first
  if (!search_result || !ROM_NO[0])
  {
    LastDiscrepancy       = 0;
    LastDeviceFlag        = false;
    LastFamilyDiscrepancy = 0;
    search_result         = false;
  }

  for (int i = 0; i < 8; i++) {
    newAddr[i] = ROM_NO[i];
  }

  return search_result;
}

void Dallas_SensorData::clear() {
  addr                  = 0u;
  value                 = 0.0f;
  start_read_failed     = 0u;
  start_read_retry      = 0u;
  read_success          = 0u;
  sensor_power_on_reset = 0u;
  read_CRC              = 0u;
  read_retry            = 0u;
  read_failed           = 0u;
  reinit_count          = 0u;
  actual_res            = 0u;


  measurementActive = false;
  valueRead         = false;
  lastReadError     = false;
  fixed_resolution  = false;
# ifndef LIMIT_BUILD_SIZE
  parasitePowered = false;
# endif // ifndef LIMIT_BUILD_SIZE
}

void Dallas_SensorData::set_measurement_inactive() {
  measurementActive = false;
  value             = 0.0f;
  valueRead         = false;
}

bool Dallas_SensorData::initiate_read(int8_t gpio_rx, int8_t gpio_tx, int8_t res) {
  if (addr == 0) { return false; }
  uint8_t tmpaddr[8];

  Dallas_uint64_to_addr(addr, tmpaddr);

  if (lastReadError) {
    if (!check_sensor(gpio_rx, gpio_tx, res)) {
      return false;
    }
    lastReadError = false;
  }

  if (!Dallas_address_ROM(tmpaddr, gpio_rx, gpio_tx)) {
    ++start_read_retry;
  # ifndef LIMIT_BUILD_SIZE

    if (!parasitePowered) {
      //      Dallas_is_parasite(tmpaddr, gpio_rx, gpio_tx, parasitePowered);
    }
# endif // ifndef LIMIT_BUILD_SIZE

    if (!Dallas_address_ROM(tmpaddr, gpio_rx, gpio_tx)) {
      ++start_read_failed;
      lastReadError = true;
      return false;
    }
  }
  Dallas_write(0x44, gpio_rx, gpio_tx); // Take temperature measurement
  return true;
}

bool Dallas_SensorData::collect_value(int8_t gpio_rx, int8_t gpio_tx) {
  if ((addr != 0) && measurementActive) {
    uint8_t tmpaddr[8];
    Dallas_uint64_to_addr(addr, tmpaddr);

    uint8_t nrRetries = 2;

    while (nrRetries) {
      --nrRetries;
      Dallas_read_result res = Dallas_readTemp(tmpaddr, &value, gpio_rx, gpio_tx);

      switch (res)
      {
        case Dallas_read_result::OK:
          ++read_success;
          lastReadError = false;
          valueRead     = true;
          return true;
        case Dallas_read_result::PowerOnResetValue:
          // No need to retry, sensor did reset
          nrRetries = 0;
          ++sensor_power_on_reset;
          break;
        case Dallas_read_result::CRCerr:
          ++read_CRC;
          ++read_retry;
          break;
        case Dallas_read_result::NoReply:
          // No need to retry, sensor not found
          nrRetries = 0;
          ++start_read_failed;
          break;
      }
# ifndef LIMIT_BUILD_SIZE

      if (!parasitePowered) {
        Dallas_is_parasite(tmpaddr, gpio_rx, gpio_tx, parasitePowered);
      }
# endif // ifndef LIMIT_BUILD_SIZE
    }
  }
  valueRead     = false;
  lastReadError = true;
  ++read_failed;
  return false;
}

String Dallas_SensorData::get_formatted_address() const {
  if (addr == 0) { return EMPTY_STRING; }

  uint8_t tmpaddr[8];

  Dallas_uint64_to_addr(addr, tmpaddr);
  return Dallas_format_address(tmpaddr, fixed_resolution);
}

bool Dallas_SensorData::check_sensor(int8_t gpio_rx, int8_t gpio_tx, int8_t res) {
  if (addr == 0) { return false; }
  uint8_t tmpaddr[8];

  fixed_resolution = false; // reset

  Dallas_uint64_to_addr(addr, tmpaddr);
# ifndef LIMIT_BUILD_SIZE

  if (!parasitePowered) {
    Dallas_is_parasite(tmpaddr, gpio_rx, gpio_tx, parasitePowered);
  }
# endif // ifndef LIMIT_BUILD_SIZE

  actual_res = Dallas_getResolution(tmpaddr, gpio_rx, gpio_tx, fixed_resolution);

  if (actual_res == 0) {
    ++read_failed;
    lastReadError = true;
    return false;
  }

  if ((res != actual_res) && !fixed_resolution) {
    if (!Dallas_setResolution(tmpaddr, res, gpio_rx, gpio_tx)) {
      return false;
    }
    actual_res = res; // Update for later use
  }

  return true;
}

#endif // if FEATURE_DALLAS_HELPER
