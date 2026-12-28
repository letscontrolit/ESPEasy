#include "_Plugin_Helper.h"
#ifdef USES_P134

// #######################################################################################################
// #################################### Plugin 134: A02YYUW Distance #####################################
// #######################################################################################################

/**
 * 2026-12-09 alexbn71  : Read the serial data from PLUGIN_TEN_PER_SECOND, without delay(), and report
 *                        the latest frame on PLUGIN_READ instead of the oldest one still buffered
 * 2025-01-12 tonhuisman: Add support for MQTT AutoDiscovery
 * 2022-09-10 tonhuisman: Remove TESTING tag, code improvements
 * 2022-08-01 tonhuisman: Implement P134_data_struct to enable multi-instance use, set TESTING tag
 *                        Transform error numbers to meaningful text
 * 2022-07-18 tonhuisman: Migrate plugin to ESPEasy mega branch as P134
 * 2021-08-18 seb82     : Published initial plugin (P251) in the ESPEasy forum:
 *                        https://www.letscontrolit.com/forum/viewtopic.php?p=54458#p54458
 **/
# define PLUGIN_134
# define PLUGIN_ID_134          134
# define PLUGIN_NAME_134        "Distance - A02YYUW"
# define PLUGIN_VALUENAME1_134  "Distance"

# include "./src/PluginStructs/P134_data_struct.h"

boolean Plugin_134(uint8_t function, struct EventStruct *event, String& string)
{
  boolean success = false;

  switch (function)
  {
    case PLUGIN_DEVICE_ADD:
    {
      auto& dev = Device[++deviceCount];
      dev.Number         = PLUGIN_ID_134;
      dev.Type           = DEVICE_TYPE_SERIAL;
      dev.VType          = Sensor_VType::SENSOR_TYPE_SINGLE;
      dev.FormulaOption  = true;
      dev.ValueCount     = 1;
      dev.SendDataOption = true;
      dev.TimerOption    = true;

      break;
    }

    case PLUGIN_GET_DEVICENAME:
    {
      string = F(PLUGIN_NAME_134);

      break;
    }

    case PLUGIN_GET_DEVICEVALUENAMES:
    {
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[0], PSTR(PLUGIN_VALUENAME1_134));

      break;
    }

    # if FEATURE_MQTT_DISCOVER
    case PLUGIN_GET_DISCOVERY_VTYPES:
    {
      success = getDiscoveryVType(event, Plugin_QueryVType_Distance, 255, event->Par5);;
      break;
    }
    # endif // if FEATURE_MQTT_DISCOVER

    case PLUGIN_GET_DEVICEGPIONAMES:
    {
      serialHelper_getGpioNames(event, false, true); // TX optional

      break;
    }

    case PLUGIN_WEBFORM_SHOW_CONFIG:
    {
      string += serialHelper_getSerialTypeLabel(event);

      success = true;
      break;
    }

    case PLUGIN_INIT:
    {
      initPluginTaskData(event->TaskIndex, new (std::nothrow) P134_data_struct(CONFIG_PORT, CONFIG_PIN1, CONFIG_PIN2));
      P134_data_struct *P134_data = static_cast<P134_data_struct *>(getPluginTaskData(event->TaskIndex));

      success = (nullptr != P134_data) && P134_data->isInitialized();

      break;
    }

    case PLUGIN_TEN_PER_SECOND:
    {
      P134_data_struct *P134_data = static_cast<P134_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P134_data) {
        P134_data->loop();
        success = true;
      }

      break;
    }

    case PLUGIN_READ:
    {
      P134_data_struct *P134_data = static_cast<P134_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P134_data) {
        success = P134_data->plugin_read(event);
      }

      break;
    }
  }
  return success;
}

#endif // USES_P134
