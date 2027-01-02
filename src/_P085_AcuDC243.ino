#include "_Plugin_Helper.h"
#ifdef USES_P085

// #######################################################################################################
// ############################# Plugin 085: AccuEnergy AcuDC24x #########################################
// #######################################################################################################

# include "src/PluginStructs/P085_data_struct.h"

/*

   Circuit wiring
    GPIO Setting 1 -> RX
    GPIO Setting 2 -> TX
    GPIO Setting 3 -> DE/RE pin for MAX485
    Use 1kOhm in serie on datapins!
 */

/** Changelog:
 * 2025-01-12 tonhuisman: Implement support for MQTT AutoDiscovery (partially)
 * 2025-01-12 tonhuisman: Add support for MQTT AutoDiscovery (not supported yet for AcuDC)
 */

# define PLUGIN_085
# define PLUGIN_ID_085         85
# define PLUGIN_NAME_085       "Energy - AccuEnergy AcuDC24x"
# define PLUGIN_VALUENAME1_085 ""


boolean Plugin_085(uint8_t function, struct EventStruct *event, String& string) {
  boolean success = false;

  switch (function) {
    case PLUGIN_DEVICE_ADD: {
      auto& dev = Device[++deviceCount];
      dev.Number             = PLUGIN_ID_085;
      dev.Type               = DEVICE_TYPE_SERIAL_PLUS1; // connected through 3 datapins
      dev.VType              = Sensor_VType::SENSOR_TYPE_QUAD;
      dev.FormulaOption      = true;
      dev.ValueCount         = P085_NR_OUTPUT_VALUES;
      dev.OutputDataType     = Output_Data_type_t::Simple;
      dev.SendDataOption     = true;
      dev.TimerOption        = true;
      dev.ExitTaskBeforeSave = false;
      dev.PluginStats        = true;
      dev.MqttStateClass     = true;
      dev.setPin3Direction(gpio_direction::gpio_output);
      break;
    }

    case PLUGIN_GET_DEVICENAME: {
      string = F(PLUGIN_NAME_085);
      break;
    }

    case PLUGIN_GET_DEVICEVALUENAMES: {
      for (uint8_t i = 0; i < VARS_PER_TASK; ++i) {
        if (i < P085_NR_OUTPUT_VALUES) {
          const uint8_t pconfigIndex = i + P085_QUERY1_CONFIG_POS;
          uint8_t choice             = PCONFIG(pconfigIndex);
          ExtraTaskSettings.setTaskDeviceValueName(i, Plugin_085_valuename(choice, false));
        } else {
          ExtraTaskSettings.clearTaskDeviceValueName(i);
        }
      }
      break;
    }

    case PLUGIN_GET_DEVICEGPIONAMES: {
      serialHelper_getGpioNames(event);
      event->String3 = formatGpioName_output_optional(F("DE"));
      break;
    }

    # if FEATURE_MQTT_DISCOVER
    case PLUGIN_GET_DISCOVERY_VTYPES:
    {
      success = getDiscoveryVType(event, Plugin_085_QueryVType, P085_QUERY1_CONFIG_POS, event->Par5);
      break;
    }
    # endif // if FEATURE_MQTT_DISCOVER

    case PLUGIN_WEBFORM_SHOW_CONFIG:
    {
      string += serialHelper_getSerialTypeLabel(event);
      success = true;
      break;
    }

    case PLUGIN_SET_DEFAULTS: {
      P085_DEV_ID   = P085_DEV_ID_DFLT;
      P085_MODEL    = P085_MODEL_DFLT;
      P085_BAUDRATE = P085_BAUDRATE_DFLT;
      P085_QUERY1   = P085_QUERY1_DFLT;
      P085_QUERY2   = P085_QUERY2_DFLT;
      P085_QUERY3   = P085_QUERY3_DFLT;
      P085_QUERY4   = P085_QUERY4_DFLT;

      success = true;
      break;
    }

    case PLUGIN_WRITE: {
      break;
    }

    case PLUGIN_WEBFORM_SHOW_SERIAL_PARAMS:
    {
      String options_baudrate[6];

      for (int i = 0; i < 6; ++i) {
        options_baudrate[i] = String(p085_storageValueToBaudrate(i));
      }
      const FormSelectorOptions selector(6, options_baudrate);
      selector.addFormSelector(F("Baud Rate"), P085_BAUDRATE_LABEL, P085_BAUDRATE);
      addUnit(F("baud"));
      addFormNumericBox(F("Modbus Address"), P085_DEV_ID_LABEL, P085_DEV_ID, 1, 247);
      break;
    }

    case PLUGIN_WEBFORM_LOAD_OUTPUT_SELECTOR:
    {
      const __FlashStringHelper *options[P085_NR_OUTPUT_OPTIONS];

      for (int i = 0; i < P085_NR_OUTPUT_OPTIONS; ++i) {
        options[i] = Plugin_085_valuename(i, true);
      }

      for (uint8_t i = 0; i < P085_NR_OUTPUT_VALUES; ++i) {
        const uint8_t pconfigIndex = i + P085_QUERY1_CONFIG_POS;
        sensorTypeHelper_loadOutputSelector(event, pconfigIndex, i, P085_NR_OUTPUT_OPTIONS, options);
      }
      success = true;

      break;
    }

    case PLUGIN_WEBFORM_LOAD: {
      P085_data_struct *P085_data =
        static_cast<P085_data_struct *>(getPluginTaskData(event->TaskIndex));

      if ((nullptr != P085_data) && P085_data->isInitialized()) {
        addFormNote(P085_data->modbus.detected_device_description);
        addRowLabel(F("Checksum (pass/fail/nodata)"));
        uint32_t reads_pass, reads_crc_failed, reads_nodata;
        P085_data->modbus.getStatistics(reads_pass, reads_crc_failed, reads_nodata);
        addHtml(strformat(F("%u/%u/%u"), reads_pass, reads_crc_failed, reads_nodata));

        addFormSubHeader(F("Calibration"));

        // Calibration data is stored in the AcuDC module, not in the settings of ESPeasy.
        {
          uint8_t errorcode = 0;
          int     value     = P085_data->modbus.readHoldingRegister(0x107, errorcode);

          if (errorcode == 0) {
            addFormNumericBox(F("Full Range Voltage Value"), F("fr_volt"), value, 5, 9999);
            addUnit('V');
          }
          value = P085_data->modbus.readHoldingRegister(0x104, errorcode);

          if (errorcode == 0) {
            addFormNumericBox(F("Full Range Current Value"), F("fr_curr"), value, 20, 50000);
            addUnit('A');
          }
          value = P085_data->modbus.readHoldingRegister(0x105, errorcode);

          if (errorcode == 0) {
            addFormNumericBox(F("Full Range Shunt Value"), F("fr_shunt"), value, 50, 100);
            addUnit(F("mV"));
          }

          addFormSubHeader(F("Logging"));

          value = P085_data->modbus.readHoldingRegister(0x500, errorcode);

          const bool enLogShown = errorcode == 0;

          if (enLogShown) {
            addFormCheckBox(F("Enable data logging"), F("en_log"), value);
          }
          value = P085_data->modbus.readHoldingRegister(0x501, errorcode);

          if (errorcode == 0) {
            addRowLabel(F("Mode of data logging"));
            addHtmlInt(value);
          }
          value = P085_data->modbus.readHoldingRegister(0x502, errorcode);

          // Only show when "en_log" is also shown, as "log_int" is used on save to detect whether "en_log" was present.
          if (enLogShown && (errorcode == 0)) {
            addFormNumericBox(F("Log Interval"), F("log_int"), value, 1, 1440);
            addUnit(F("minutes"));
          }
        }

        addFormSubHeader(F("Logged Values"));
        p085_showValueLoadPage(P085_QUERY_Wh_imp, event);
        p085_showValueLoadPage(P085_QUERY_Wh_exp, event);
        p085_showValueLoadPage(P085_QUERY_Wh_tot, event);
        p085_showValueLoadPage(P085_QUERY_Wh_net, event);
        p085_showValueLoadPage(P085_QUERY_h_tot,  event);
        p085_showValueLoadPage(P085_QUERY_h_load, event);

        // Checkbox is always presented unchecked.
        // Must check and save to clear the stored accumulated values in the sensor.
        addFormCheckBox(F("Clear logged values"), F("clear_log"), false);
        addFormNote(F("Will clear all logged values when checked and saved"));
      }

      success = true;
      break;
    }

    case PLUGIN_WEBFORM_SAVE: {
      // Save normal parameters
      for (int i = 0; i < P085_QUERY1_CONFIG_POS; ++i) {
        pconfig_webformSave(event, i);
      }

      // Save output selector parameters.
      for (uint8_t i = 0; i < P085_NR_OUTPUT_VALUES; ++i) {
        const uint8_t pconfigIndex = i + P085_QUERY1_CONFIG_POS;
        const uint8_t choice       = PCONFIG(pconfigIndex);
        sensorTypeHelper_saveOutputSelector(event, pconfigIndex, i, Plugin_085_valuename(choice, false));
      }
      P085_data_struct *P085_data =
        static_cast<P085_data_struct *>(getPluginTaskData(event->TaskIndex));

      if ((nullptr != P085_data) && P085_data->isInitialized()) {
        // Fields are not present when the meter didn't respond while loading the page.
        // Only write those present, to not overwrite the values stored in the meter with 0.
        int value{};

        if (getCheckWebserverArg_int(F("log_int"), value)) {
          P085_data->modbus.writeMultipleRegisters(0x500, isFormItemChecked(F("en_log")) ? 1 : 0);
          delay(1);

          P085_data->modbus.writeMultipleRegisters(0x502, value);
          delay(1);
        }

        if (getCheckWebserverArg_int(F("fr_curr"), value)) {
          P085_data->modbus.writeMultipleRegisters(0x104, value);
          delay(1);
        }

        if (getCheckWebserverArg_int(F("fr_shunt"), value)) {
          P085_data->modbus.writeMultipleRegisters(0x105, value);
          delay(1);
        }

        if (getCheckWebserverArg_int(F("fr_volt"), value)) {
          P085_data->modbus.writeMultipleRegisters(0x107, value);
          delay(1);
        }

        if (isFormItemChecked(F("clear_log")))
        {
          // Clear all logged values in the meter.
          P085_data->modbus.writeMultipleRegisters(0x122, 0x0A); // Clear Energy
          P085_data->modbus.writeMultipleRegisters(0x123, 0x0A); // Clear Meter Running Hour
          P085_data->modbus.writeMultipleRegisters(0x124, 0x0A); // Clear Meter Load Hour
          P085_data->modbus.writeMultipleRegisters(0x127, 0x0A); // Clear Ah
          P085_data->modbus.writeMultipleRegisters(0x128, 0x0A); // Clear Min/Max value
          P085_data->modbus.writeMultipleRegisters(0x129, 0x0A); // Clear Data Logging
        }
      }


      success = true;
      break;
    }

    case PLUGIN_INIT: {
      const int16_t serial_rx      = CONFIG_PIN1;
      const int16_t serial_tx      = CONFIG_PIN2;
      const ESPEasySerialPort port = static_cast<ESPEasySerialPort>(CONFIG_PORT);
      initPluginTaskData(event->TaskIndex, new (std::nothrow) P085_data_struct());
      P085_data_struct *P085_data =
        static_cast<P085_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr == P085_data) {
        return success;
      }

      if (P085_data->init(port, serial_rx, serial_tx, P085_DEPIN,
                          p085_storageValueToBaudrate(P085_BAUDRATE),
                          P085_DEV_ID)) {
        serialHelper_log_GpioDescription(port, serial_rx, serial_tx);
        success = true;
      } else {
        clearPluginTaskData(event->TaskIndex);
      }
      break;
    }

    case PLUGIN_EXIT: {
      success = true;
      break;
    }

    case PLUGIN_READ: {
      P085_data_struct *P085_data =
        static_cast<P085_data_struct *>(getPluginTaskData(event->TaskIndex));

      if ((nullptr != P085_data) && P085_data->isInitialized()) {
        for (int i = 0; i < P085_NR_OUTPUT_VALUES; ++i) {
          UserVar.setFloat(event->TaskIndex, i, p085_readValue(PCONFIG(i + P085_QUERY1_CONFIG_POS), event));
          delay(1);
        }

        success = true;
      }
      break;
    }
# if FEATURE_PACKED_RAW_DATA
    case PLUGIN_GET_PACKED_RAW_DATA:
    {
      // FIXME TD-er: Same code as in P102, share in LoRa code.
      P085_data_struct *P085_data =
        static_cast<P085_data_struct *>(getPluginTaskData(event->TaskIndex));

      if ((nullptr != P085_data) && P085_data->isInitialized()) {
        // Matching JS code:
        // return decode(bytes, [header, uint8, int32_1e4, uint8, int32_1e4, uint8, int32_1e4, uint8, int32_1e4],
        //   ['header', 'unit1', 'val_1', 'unit2', 'val_2', 'unit3', 'val_3', 'unit4', 'val_4']);
        for (uint8_t i = 0; i < VARS_PER_TASK; ++i) {
          const uint8_t pconfigIndex = i + P085_QUERY1_CONFIG_POS;
          const uint8_t choice       = PCONFIG(pconfigIndex);
          string += LoRa_addInt(choice, PackedData_uint8);
          string += LoRa_addFloat(UserVar[event->BaseVarIndex + i], PackedData_int32_1e4);
        }
        event->Par1 = 8; // valuecount

        success = true;
      }
      break;
    }
# endif // if FEATURE_PACKED_RAW_DATA
  }
  return success;
}

#endif // USES_P085
