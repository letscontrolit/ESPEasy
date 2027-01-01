#include "_Plugin_Helper.h"
#ifdef USES_P071

// #######################################################################################################
// ############################# Plugin 071: Kamstrup Multical 401 #######################################
// #######################################################################################################

// IR RX/TX sensor based on http://wiki.hal9k.dk/projects/kamstrup
// schematic http://wiki.hal9k.dk/_media/projects/kamstrup/schematic.pdf
// software based on http://elektronikforumet.com/forum/viewtopic.php?f=2&t=79853

// Device pin 1 = RX
// Device pin 2 = TX

/** Changelog:
 * 2026-12-31 tonhuisman: Receive the data in the background, to not block other tasks, move code to P071_data_struct
 * 2025-06-14 tonhuisman: Add support for Custom Value Type per task value
 * 2025-01-12 tonhuisman: Add support for MQTT AutoDiscovery (not supported yet for Kamstrup)
 * 2025-01-04 tonhuisman: Reformat source using Uncrustify, minor code optimizations
 * 2024-01-06 tonhuisman: Disable unused variables and some unused code, log optimizations
 * 2024-01-06 tonhuisman: Start changelog, newest entry on top
 */

# include "src/PluginStructs/P071_data_struct.h"

# define PLUGIN_071
# define PLUGIN_ID_071         71
# define PLUGIN_NAME_071       "Communication - Kamstrup Multical 401"
# define PLUGIN_VALUENAME1_071 "Heat"
# define PLUGIN_VALUENAME2_071 "Volume"

boolean Plugin_071(uint8_t function, struct EventStruct *event, String& string)
{
  boolean success = false;

  switch (function)
  {
    case PLUGIN_DEVICE_ADD:
    {
      auto& dev = Device[++deviceCount];
      dev.Number         = PLUGIN_ID_071;
      dev.Type           = DEVICE_TYPE_SERIAL;
      dev.VType          = Sensor_VType::SENSOR_TYPE_DUAL;
      dev.FormulaOption  = true;
      dev.ValueCount     = 2;
      dev.SendDataOption = true;
      dev.TimerOption    = true;
      dev.CustomVTypeVar = true;
      break;
    }

    case PLUGIN_GET_DEVICENAME:
    {
      string = F(PLUGIN_NAME_071);
      break;
    }

    case PLUGIN_GET_DEVICEVALUENAMES:
    {
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[0], PSTR(PLUGIN_VALUENAME1_071));
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[1], PSTR(PLUGIN_VALUENAME2_071));
      break;
    }

    case PLUGIN_GET_DEVICEGPIONAMES:
    {
      serialHelper_getGpioNames(event);
      break;
    }

    # if FEATURE_MQTT_DISCOVER || FEATURE_CUSTOM_TASKVAR_VTYPE
    case PLUGIN_GET_DISCOVERY_VTYPES:
    {
      #  if FEATURE_CUSTOM_TASKVAR_VTYPE

      for (uint8_t i = 0; i < event->Par5; ++i) {
        event->ParN[i] = ExtraTaskSettings.getTaskVarCustomVType(i);  // Custom/User selection
      }
      #  else // if FEATURE_CUSTOM_TASKVAR_VTYPE
      event->Par1 = static_cast<int>(Sensor_VType::SENSOR_TYPE_NONE); // Not yet supported
      #  endif // if FEATURE_CUSTOM_TASKVAR_VTYPE
      success = true;
      break;
    }
    # endif // if FEATURE_MQTT_DISCOVER || FEATURE_CUSTOM_TASKVAR_VTYPE

    case PLUGIN_WEBFORM_SHOW_CONFIG:
    {
      string += serialHelper_getSerialTypeLabel(event);
      success = true;
      break;
    }

    case PLUGIN_INIT:
    {
      success = initPluginTaskData(event->TaskIndex, new (std::nothrow) P071_data_struct());
      break;
    }

    case PLUGIN_WEBFORM_LOAD:
    {
      success = true;
      break;
    }

    case PLUGIN_WEBFORM_SAVE: {
      success = true;
      break;
    }

    case PLUGIN_FIFTY_PER_SECOND:
    {
      P071_data_struct *P071_data =
        static_cast<P071_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P071_data) {
        if (P071_data->loop()) {
          // Reading is finished, handle the result in PLUGIN_READ
          Scheduler.schedule_task_device_timer(event->TaskIndex, millis());
        }
        success = true;
      }
      break;
    }

    case PLUGIN_READ:
    {
      P071_data_struct *P071_data =
        static_cast<P071_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P071_data) {
        if (P071_data->isFinished()) {
          // Get in sync with the interval again
          Scheduler.reschedule_task_device_timer(event->TaskIndex, P071_data->getReadStart());

          float energy{};
          float volume{};

          if (P071_data->getValues(energy, volume)) {
            UserVar.setFloat(event->TaskIndex, 0, energy); // gives energy in Wh
            UserVar.setFloat(event->TaskIndex, 1, volume); // gives volume in liters
          }

          // When reading failed, the previous values are sent
          success = true;
        } else if (!P071_data->isReading()) {
          // The reply is received in PLUGIN_FIFTY_PER_SECOND
          P071_data->startRead(static_cast<ESPEasySerialPort>(CONFIG_PORT), CONFIG_PIN1, CONFIG_PIN2);
        }
      }
      break;
    }
  }
  return success;
}

#endif // USES_P071
