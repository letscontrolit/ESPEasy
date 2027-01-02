#include "_Plugin_Helper.h"
#ifdef USES_P040


// #######################################################################################################
// #################################### Plugin 040: Serial RFID ID-12 ####################################
// #######################################################################################################

/** Changelog:
 * 2025-06-14 tonhuisman: Add support for Custom Value Type per task value
 * 2025-01-12 tonhuisman: Add support for MQTT AutoDiscovery (not supported for RFID)
 * 2025-01-03 tonhuisman: Format source code and small code size reductions
 * TODO: Implement ESPEasySerial
 */
# define PLUGIN_040
# define PLUGIN_ID_040         40
# define PLUGIN_NAME_040       "RFID - ID12LA/RDM6300"
# define PLUGIN_VALUENAME1_040 "Tag"

# define P040_READ_TIMEOUT     100 // msec, receiving a complete tag takes ~15 msec at 9600 baud

boolean Plugin_040_init = false;

boolean Plugin_040(uint8_t function, struct EventStruct *event, String& string)
{
  boolean success = false;

  switch (function)
  {
    case PLUGIN_DEVICE_ADD:
    {
      auto& dev = Device[++deviceCount];
      dev.Number         = PLUGIN_ID_040;
      dev.VType          = Sensor_VType::SENSOR_TYPE_ULONG;
      dev.ValueCount     = 1;
      dev.SendDataOption = true;
      dev.CustomVTypeVar = true;
      break;
    }

    case PLUGIN_GET_DEVICENAME:
    {
      string = F(PLUGIN_NAME_040);
      break;
    }

    case PLUGIN_GET_DEVICEVALUENAMES:
    {
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[0], PSTR(PLUGIN_VALUENAME1_040));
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

    case PLUGIN_INIT:
    {
      Plugin_040_init = true;
      ESPEASY_SERIAL_0.begin(9600);
      success = true;
      break;
    }

    case PLUGIN_TASKTIMER_IN:
    {
      if (Plugin_040_init) {
        // Reset card id on timeout
        UserVar.setSensorTypeLong(event->TaskIndex, 0);
        #ifndef BUILD_NO_DEBUG
        addLog(LOG_LEVEL_INFO, F("RFID : Removed Tag"));
        #endif // ifndef BUILD_NO_DEBUG
        sendData(event);
        success = true;
      }
      break;
    }

    case PLUGIN_SERIAL_IN:
    {
      if (Plugin_040_init)
      {
        success = true;
        uint8_t val = 0;
        uint8_t code[6];
        uint8_t checksum  = 0;
        uint8_t bytesread = 0;
        uint8_t tempbyte  = 0;

        if ((val = ESPEASY_SERIAL_0.read()) == 2)
        {                          // check for header
          bytesread = 0;
          const uint32_t start = millis();

          while (bytesread < 12) { // read 10 digit code + 2 digit checksum
            if (timePassedSince(start) > P040_READ_TIMEOUT) {
              break;               // Incomplete message, don't wait forever
            }

            if (ESPEASY_SERIAL_0.available() > 0) {
              val = ESPEASY_SERIAL_0.read();

              if ((val == 0x0D) || (val == 0x0A) || (val == 0x03) || (val == 0x02)) {
                // if header or stop bytes before the 10 digit reading
                break;
              }

              // Do Ascii/Hex conversion:
              if (isDigit(val)) {
                val = val - '0';
              }
              else if ((val >= 'A') && (val <= 'F')) {
                val = 10 + val - 'A';
              }

              // Every two hex-digits, add uint8_t to code:
              if ((bytesread & 1) == 1) {
                // make some space for this hex-digit by
                // shifting the previous hex-digit with 4 bits to the left:
                code[bytesread >> 1] = (val | (tempbyte << 4));

                if (bytesread >> 1 != 5) {          // If we're at the checksum uint8_t,
                  checksum ^= code[bytesread >> 1]; // Calculate the checksum... (XOR)
                }
              }
              else {
                tempbyte = val; // Store the first hex digit first...
              }
              bytesread++;      // ready to read next digit
            } else {
              delay(0);
            }
          }
        }

        if (bytesread == 12)
        {
          if (code[5] == checksum)
          {
            // temp woraround, ESP Easy framework does not currently prepare this...
            taskIndex_t index = INVALID_TASK_INDEX;
            constexpr pluginID_t PLUGIN_ID_P040_ID12(PLUGIN_ID_040);

            for (taskIndex_t y = 0; y < TASKS_MAX; ++y) {
              if (Settings.getPluginID_for_task(y) == PLUGIN_ID_P040_ID12) {
                index = y;
              }
            }
            const deviceIndex_t DeviceIndex = getDeviceIndex_from_TaskIndex(index);

            if (!validDeviceIndex(DeviceIndex)) {
              break;
            }
            event->setTaskIndex(index);

            if (!validUserVarIndex(event->BaseVarIndex)) {
              break;
            }
            checkDeviceVTypeForTask(event);

            // endof workaround

            uint32_t key = 0, old_key = 0;
            old_key = UserVar.getSensorTypeLong(event->TaskIndex);

            for (uint8_t i = 1; i < 5; ++i) { key = key | (((uint32_t)code[i] << ((4 - i) * 8))); }
            bool new_key = false;

            if (old_key != key) {
              UserVar.setSensorTypeLong(event->TaskIndex, key);
              new_key = true;
            }

            if (loglevelActiveFor(LOG_LEVEL_INFO)) {
              String log = F("RFID : ");

              if (new_key) {
                log += F("New Tag: ");
              } else {
                log += F("Old Tag: ");
              }
              log += key;
              addLogMove(LOG_LEVEL_INFO, log);
            }

            if (new_key) { sendData(event); }
            Scheduler.setPluginTaskTimer(500, event->TaskIndex, event->Par1);
          }
        }
      }
      break;
    }
  }
  return success;
}

#endif // USES_P040
