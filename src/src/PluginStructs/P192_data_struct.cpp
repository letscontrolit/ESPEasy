#include "../PluginStructs/P192_data_struct.h"

#ifdef USES_P192

# include "../ESPEasyCore/ESPEasyGPIO.h"

P192_data_struct::P192_data_struct(struct EventStruct *event) :
  _data(
    PLUGIN_SMCP,
    CONFIG_PORT,
    P009_DEBOUNCE,
    P009_DC_MAX_INT,
    P009_LP_MIN_INT,
    P009_DOUBLECLICK,
    P009_LONGPRESS,
    P009_SAFE_BTN != 0,
    P009_BOOTSTATE)
{
  // Turn on Pullup resistor
  setSMCPInputAndPullupMode(_data._pin, true);

  // read and store current state to prevent switching at boot time
  // "state" could be -1, 0 or 1
  const int8_t state = GPIO_SMCP_Read(_data._pin);

  _data.init(
    event,
    state,
    (state == -1) ? PIN_MODE_OFFLINE : PIN_MODE_INPUT_PULLUP);

  if (loglevelActiveFor(LOG_LEVEL_INFO)) {
    addLog(LOG_LEVEL_INFO, concat(F("SMCP INIT="), state));
  }
}

void P192_data_struct::tenPerSecond(struct EventStruct *event)
{
  _data.tenPerSecond(event, F("SMCP"), GPIO_SMCP_Read(_data._pin));
}

#endif // ifdef USES_P192
