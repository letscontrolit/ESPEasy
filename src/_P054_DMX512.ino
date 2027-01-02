#include "_Plugin_Helper.h"
#ifdef USES_P054

// #######################################################################################################
// ######################################## Plugin 054: DMX512 TX ########################################
// #######################################################################################################

/** Changelog:
 * 2026-12-31 tonhuisman: Move runtime data to P054_data_struct, so multiple tasks can be used, each with their own port and buffer
 * 2024-09-21 tonhuisman: Use Direct-GPIO for interacting with GPIO pins for speed & timing accuracy
 *                        Use ESPEasySerial for more flexible serial configuration
 * 2024-09-20 tonhuisman: Reformat source, allow GPIO selection on ESP32 by _not_ resetting to GPIO 2 when not ESP8266
 * 2024-09-20 Start changelog
 */

// ESPEasy Plugin to control DMX-512 Devices (DMX 512/1990; DIN 56930-2) like Dimmer-Packs, LED-Bars, Moving-Heads, Event-Lighting
// written by Jochen Krapf (jk@nerd2nerd.org)

// List of commands:
// (1) DMX,<param>
// (2) DMX,<param>,<param>,<param>, ...

// List of DMX params:
// (a) <value>
//     DMX-value (0...255) to write to the next channel address (1...512) starting with 1
// (b) <channel>=<value>
//     DMX-value (0...255) to write to the given channel address (1...512).
// (c) <channel>=<value>,<value>,<value>,...
//     List of DMX-values (0...255) to write beginning with the given channel address (1...512).
// (d) "OFF"
//     Set DMX-values of all channels to 0.
// (e) "ON"
//     Set DMX-values of all channels to 255.
// (f) "LOG"
//     Print DMX-values of all channels to log output.

// Examples:
// DMX,123"   Set channel 1 to value 123
// DMX,123,22,33,44"   Set channel 1 to value 123, channel 2 to 22, channel 3 to 33, channel 4 to 44
// DMX,5=123"   Set channel 5 to value 123
// DMX,5=123,22,33,44"   Set channel 5 to value 123, channel 6 to 22, channel 7 to 33, channel 8 to 44
// DMX,5=123,8=44"   Set channel 5 to value 123, channel 8 to 44
// DMX,OFF"   Pitch Black

// Transceiver:
// SN75176 or MAX485 or LT1785 or ...
// Pin 5: GND
// Pin 2, 3, 8: +5V
// Pin 4: to ESP D4
// Pin 6: DMX+ (hot)
// Pin 7: DMX- (cold)

// XLR Plug:
// Pin 1: GND, Shield
// Pin 2: DMX- (cold)
// Pin 3: DMX+ (hot)

// Note: The ESP serial FIFO has size of 128 uint8_t. Therefore it is rcommented to use DMX buffer sizes below 128


// #include <*.h>   //no lib needed

# include "src/PluginStructs/P054_data_struct.h"

# define PLUGIN_054
# define PLUGIN_ID_054         54
# define PLUGIN_NAME_054       "Communication - DMX512 TX"

boolean Plugin_054(uint8_t function, struct EventStruct *event, String& string)
{
  boolean success = false;

  switch (function)
  {
    case PLUGIN_DEVICE_ADD:
    {
      auto& dev = Device[++deviceCount];
      dev.Number             = PLUGIN_ID_054;
      dev.Type               = DEVICE_TYPE_SERIAL;
      dev.VType              = Sensor_VType::SENSOR_TYPE_NONE;
      dev.SerialPortsAllowed = INCLUDE_HW_SERIAL | INCLUDE_SW_SERIAL;
      break;
    }

    case PLUGIN_GET_DEVICENAME:
    {
      string = F(PLUGIN_NAME_054);
      break;
    }

    case PLUGIN_SET_DEFAULTS:
    {
      # ifdef ESP8266
      CONFIG_PORT = static_cast<int>(ESPEasySerialPort::serial1); // Serial1 port
      CONFIG_PIN1 = -1;                                           // RX pin
      CONFIG_PIN2 = 2;                                            // TX pin
      # endif // ifdef ESP8266
      # ifdef ESP32
      CONFIG_PORT = static_cast<int>(ESPEasySerialPort::serial1); // Serial1 port
      int rxPin                    = 0;
      int txPin                    = 0;
      const ESPEasySerialPort port = static_cast<ESPEasySerialPort>(CONFIG_PORT);

      ESPeasySerialType::getSerialTypePins(port, rxPin, txPin);
      CONFIG_PIN1 = rxPin;
      CONFIG_PIN2 = txPin;
      # endif // ifdef ESP32

      P054_CHANNELS = P054_DEFAULT_CHANNELS;
      break;
    }

    case PLUGIN_WEBFORM_PRE_SERIAL_PARAMS:
    {
      if ((-1 == CONFIG_PIN2) && (2 == CONFIG_PIN1)) {
        CONFIG_PIN2 = CONFIG_PIN1;
        CONFIG_PIN1 = -1;
      }
      break;
    }

    case PLUGIN_GET_DEVICEGPIONAMES:
    {
      serialHelper_getGpioNames(event, true);
      break;
    }

    case PLUGIN_WEBFORM_LOAD:
    {
      addFormNumericBox(F("Channels"), F("channels"), P054_CHANNELS, 1, P054_MAX_CHANNELS);
      success = true;
      break;
    }

    case PLUGIN_WEBFORM_SAVE:
    {
      # ifdef ESP8266

      if (static_cast<int>(ESPEasySerialPort::serial1) == CONFIG_PORT) {
        CONFIG_PIN2 = 2;
      }
      # endif // ifdef ESP8266

      if (Settings.Pin_status_led == CONFIG_PIN2) { // Status LED assigned to TX1?
        Settings.Pin_status_led = -1;
      }
      P054_CHANNELS = constrain(getFormItemInt(F("channels")), 1, P054_MAX_CHANNELS);
      success       = true;
      break;
    }

    case PLUGIN_INIT:
    {
      if ((-1 == CONFIG_PIN2) && (2 == CONFIG_PIN1)) { // Convert previous GPIO settings
        CONFIG_PIN2 = CONFIG_PIN1;
        CONFIG_PIN1 = -1;
      }
      int rxPin                    = CONFIG_PIN1;
      int txPin                    = CONFIG_PIN2;
      const ESPEasySerialPort port = static_cast<ESPEasySerialPort>(CONFIG_PORT);

      if ((rxPin < 0) && (txPin < 0)) {
        ESPeasySerialType::getSerialTypePins(port, rxPin, txPin);
        CONFIG_PIN1 = rxPin;
        CONFIG_PIN2 = txPin;
      }

      if (validGpio(CONFIG_PIN2)) {
        success = initPluginTaskData(event->TaskIndex, new (std::nothrow) P054_data_struct(port, rxPin, txPin, P054_CHANNELS));

        if (success) {
          P054_data_struct *P054_data = static_cast<P054_data_struct *>(getPluginTaskData(event->TaskIndex));
          success = (nullptr != P054_data) && P054_data->isInitialized();
        }
      }
      break;
    }

    case PLUGIN_WRITE:
    {
      P054_data_struct *P054_data = static_cast<P054_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P054_data) {
        success = P054_data->plugin_write(string);
      }
      break;
    }

    case PLUGIN_TEN_PER_SECOND:
    {
      P054_data_struct *P054_data = static_cast<P054_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P054_data) {
        P054_data->sendData(CONFIG_PIN2); // ESP8266: TX1 fixed to GPIO2 (D4) == onboard LED
      }
      break;
    }
  }
  return success;
}

#endif // USES_P054
