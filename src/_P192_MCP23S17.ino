#include "_Plugin_Helper.h"
#ifdef USES_P192

// #######################################################################################################
// ################################# Plugin 192: MCP23S17 (SPI) input ####################################
// #######################################################################################################

/** Changelog:
 * 2026-12-30 tonhuisman: Start plugin, SPI variant of P009 (MCP23017), re-using the settings and generic code of that plugin
 *                        (P009 is included automatically, see define_plugin_sets.h)
 *                        The SPI bus and CS pin are configured on the Hardware page, as these are also used by the smcp* commands
 */

# include "src/DataStructs/PinMode.h"
# include "src/ESPEasyCore/ESPEasyGPIO.h"
# include "src/Helpers/_Plugin_Helper_webform.h"
# include "src/Helpers/StringGenerator_GPIO.h"
# include "src/PluginStructs/P192_data_struct.h"

# define PLUGIN_192
# define PLUGIN_ID_192   192
# define PLUGIN_NAME_192 "Switch input - MCP23S17 (SPI)"

boolean Plugin_192(uint8_t function, struct EventStruct *event, String& string)
{
  boolean success = false;

  switch (function)
  {
    case PLUGIN_DEVICE_ADD:
    {
      auto& dev = Device[++deviceCount];
      dev.Number             = PLUGIN_ID_192;
      dev.Type               = DEVICE_TYPE_CUSTOM0; // SPI bus and CS pin are not configured per task
      dev.VType              = Sensor_VType::SENSOR_TYPE_SWITCH;
      dev.InverseLogicOption = true;
      dev.ValueCount         = 1;
      dev.SendDataOption     = true;
      dev.TimerOption        = true;
      dev.TimerOptional      = true;
      break;
    }

    case PLUGIN_GET_DEVICENAME:
    {
      string = F(PLUGIN_NAME_192);
      break;
    }

    case PLUGIN_WEBFORM_SHOW_GPIO_DESCR:
    {
      string  = concat(F("CS: "), formatGpioLabel(Settings.getSPI_CS_pin_MCP(), false));
      success = true;
      break;
    }

    case PLUGIN_WEBFORM_SHOW_CONFIG:
    {
      if (checkValidPortRange(PLUGIN_SMCP, CONFIG_PORT)) {
        const uint8_t pin = CONFIG_PORT - 1;

        string += strformat(F("Port %d (address %d, P%c%d)"),
                            pin + 1, pin / 16, (pin % 16) < 8 ? 'A' : 'B', pin % 8);
        success = true;
      }
      break;
    }

    case PLUGIN_WEBFORM_LOAD:
    {
      {
        const uint8_t pin = CONFIG_PORT > 0 ? CONFIG_PORT - 1 : 0;
        String portNames[16];
        int    portValues[16];

        for (uint8_t x = 0; x < 16; ++x) {
          portValues[x] = x;
          portNames[x]  = strformat(F("P%c%d"), x < 8 ? 'A' : 'B', x % 8);
        }

        addFormNumericBox(F("Hardware address"), F("paddr"), pin / 16, 0, MCP23S17_MAX_UNITS - 1);
        addFormNote(F("Selected by pins A2, A1 and A0 of the chip"));

        const FormSelectorOptions selector(16, portNames, portValues);
        selector.addFormSelector(F("Port"), F("pport"), pin % 16);

        if (Settings.getSPI_CS_pin_MCP() < 0) {
          addFormNote(F("MCP23S17 CS pin must be configured on the Hardware page"));
        }
      }

      auto it = globalMapPortStatus.find(createKey(PLUGIN_SMCP, CONFIG_PORT));

      if (it != globalMapPortStatus.end()) {
        it->second.previousTask = event->TaskIndex;
      }

      SwitchWebformLoad(
        P009_BOOTSTATE,
        P009_DEBOUNCE,
        P009_DOUBLECLICK,
        P009_DC_MAX_INT,
        P009_LONGPRESS,
        P009_LP_MIN_INT,
        P009_SAFE_BTN);

      # if FEATURE_MQTT_DISCOVER && FEATURE_MQTT_DEVICECLASS

      addFormSelector_binarySensorDeviceClass(F("MQTT Device class"),
                                              F("devcls"),
                                              P009_MQTT_DEVICECLASS);
      # endif // if FEATURE_MQTT_DISCOVER && FEATURE_MQTT_DEVICECLASS

      success = true;
      break;
    }

    case PLUGIN_WEBFORM_SAVE:
    {
      CONFIG_PORT = getFormItemInt(F("paddr")) * 16 + getFormItemInt(F("pport")) + 1;

      SwitchWebformSave(
        event->TaskIndex,
        PLUGIN_SMCP,
        P009_BOOTSTATE,
        P009_DEBOUNCE,
        P009_DOUBLECLICK,
        P009_DC_MAX_INT,
        P009_LONGPRESS,
        P009_LP_MIN_INT,
        P009_SAFE_BTN);

      # if FEATURE_MQTT_DISCOVER && FEATURE_MQTT_DEVICECLASS
      P009_MQTT_DEVICECLASS = getFormItemInt(F("devcls"));
      # endif // if FEATURE_MQTT_DISCOVER && FEATURE_MQTT_DEVICECLASS
      success = true;
      break;
    }

    case PLUGIN_INIT:
    {
      if (checkValidPortRange(PLUGIN_SMCP, CONFIG_PORT)) {
        success = initPluginTaskData(event->TaskIndex, new (std::nothrow) P192_data_struct(event));
      }
      break;
    }

    case PLUGIN_TEN_PER_SECOND:
    {
      P192_data_struct *P192_data =
        static_cast<P192_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P192_data) {
        P192_data->tenPerSecond(event);
        success = true;
      }
      break;
    }

    case PLUGIN_READ:
    {
      // We do not actually read the pin state as this is already done 10x/second
      // Instead we just send the last known state stored in Uservar
      # ifndef BUILD_NO_DEBUG

      if (loglevelActiveFor(LOG_LEVEL_INFO)) {
        addLog(LOG_LEVEL_INFO,
               strformat(F("SMCP : Port=%d State=%d"), CONFIG_PORT, static_cast<int>(UserVar[event->BaseVarIndex])));
      }
      # endif // ifndef BUILD_NO_DEBUG
      success = true;
      break;
    }

    case PLUGIN_TASKTIMER_IN:
    case PLUGIN_DEVICETIMER_IN:
    {
      Scheduler.clearGPIOTimer(PLUGIN_SMCP, event->Par1);
      GPIO_SMCP_Write(event->Par1, event->Par2);

      // WARNING: operator [] creates an entry in the map if key does not exist
      const uint32_t   key        = createKey(PLUGIN_SMCP, event->Par1);
      portStatusStruct tempStatus = globalMapPortStatus[key];

      tempStatus.state        = event->Par2;
      tempStatus.mode         = PIN_MODE_OUTPUT;
      tempStatus.forceMonitor = (tempStatus.monitor) ? 1 : 0; // added to send event for longpulse command
      savePortStatus(key, tempStatus);
      break;
    }

    // Functions that are not specific for the used chip are handled by P009
    case PLUGIN_GET_DEVICEVALUENAMES:
    # if FEATURE_MQTT_DISCOVER
    case PLUGIN_GET_DISCOVERY_VTYPES:
    # endif // if FEATURE_MQTT_DISCOVER
      success = Plugin_009(function, event, string);
      break;
  }
  return success;
}

#endif // USES_P192
