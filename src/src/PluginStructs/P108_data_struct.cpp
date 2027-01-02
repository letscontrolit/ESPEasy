#include "../PluginStructs/P108_data_struct.h"

#ifdef USES_P108


P108_data_struct::~P108_data_struct() {
  modbus.reset();
}

void P108_data_struct::reset() {
  modbus.reset();
}

bool P108_data_struct::init(ESPEasySerialPort port, const int16_t serial_rx, const int16_t serial_tx, int8_t dere_pin,
                            unsigned int baudrate, uint8_t modbusAddress) {
  return modbus.init(port, serial_rx, serial_tx, baudrate, modbusAddress, dere_pin);
}

const __FlashStringHelper* Plugin_108_valuename(uint8_t value_nr, bool displayString) {
  switch (value_nr) {
    case P108_QUERY_V: return displayString ? F("Voltage (V)") : F("V");
    case P108_QUERY_A: return displayString ? F("Current (A)") : F("A");
    case P108_QUERY_W: return displayString ? F("Active Power (W)") : F("W");
    case P108_QUERY_VA: return displayString ? F("Reactive Power (VA)") : F("VA");
    case P108_QUERY_PF: return displayString ? F("Power Factor (Pf)") : F("Pf");
    case P108_QUERY_F: return displayString ? F("Frequency (Hz)") : F("Hz");
    case P108_QUERY_Wh_imp: return displayString ? F("Import Energy (Wh)") : F("Wh_imp");
    case P108_QUERY_Wh_exp: return displayString ? F("Export Energy (Wh)") : F("Wh_exp");
    case P108_QUERY_Wh_tot: return displayString ? F("Total Energy (Wh)") : F("Wh_tot");
  }
  return F("");
}

# if FEATURE_MQTT_DISCOVER
int Plugin_108_QueryVType(uint8_t value_nr) {
  const Sensor_VType vtypes[] = {
    Sensor_VType::SENSOR_TYPE_VOLTAGE_ONLY,
    Sensor_VType::SENSOR_TYPE_CURRENT_ONLY,
    Sensor_VType::SENSOR_TYPE_POWER_USG_ONLY,
    Sensor_VType::SENSOR_TYPE_REACTIVE_POWER_ONLY,
    Sensor_VType::SENSOR_TYPE_POWER_FACT_ONLY,
    Sensor_VType::SENSOR_TYPE_FREQUENCY,
    Sensor_VType::SENSOR_TYPE_ENERGY,
    Sensor_VType::SENSOR_TYPE_ENERGY,
    Sensor_VType::SENSOR_TYPE_ENERGY,
  };
  constexpr uint8_t  valueCount = NR_ELEMENTS(vtypes);
  Sensor_VType result           = Sensor_VType::SENSOR_TYPE_NONE;

  if (value_nr < valueCount) {
    result = vtypes[value_nr];
  }
  return static_cast<int>(result);
}

# endif // if FEATURE_MQTT_DISCOVER

int p108_storageValueToBaudrate(uint8_t baudrate_setting) {
  switch (baudrate_setting) {
    case 0:
      return 1200;
    case 1:
      return 2400;
    case 2:
      return 4800;
    case 3:
      return 9600;
  }
  return 9600;
}

float p108_readValue(uint8_t query, struct EventStruct *event) {
  uint8_t  errorcode          = -1;   // DF - not present in P085
  float    value              = 0.0f; // DF - not present in P085
  uint32_t value32            = 0;
  uint16_t address32          = 0;
  bool     is32bit            = false;
  P108_data_struct *P108_data =
    static_cast<P108_data_struct *>(getPluginTaskData(event->TaskIndex));

  if ((nullptr != P108_data) && P108_data->isInitialized()) {
    switch (query) {
      case P108_QUERY_V:
        value = P108_data->modbus.readHoldingRegister(0x0C, errorcode) / 10.0f;  // 0.1 V => V
        break;
      case P108_QUERY_A:
        value = P108_data->modbus.readHoldingRegister(0x0D, errorcode) / 100.0f; // 0.01 A => A
        break;
      case P108_QUERY_W:
        value = fromTwosComplement(P108_data->modbus.readHoldingRegister(0x0E, errorcode), 16); // Signed value
        break;
      case P108_QUERY_VA:
        value = fromTwosComplement(P108_data->modbus.readHoldingRegister(0x0F, errorcode), 16); // Signed value
        break;
      case P108_QUERY_PF:
        value = P108_data->modbus.readHoldingRegister(0x10, errorcode) / 1000.0f; // 0.001 Pf => Pf
        break;
      case P108_QUERY_F:
        value = P108_data->modbus.readHoldingRegister(0x11, errorcode) / 100.0f;  // 0.01 Hz => Hz
        break;
      case P108_QUERY_Wh_imp:
        address32 = 0x0A;
        is32bit   = true;
        break;
      case P108_QUERY_Wh_exp:
        address32 = 0x08;
        is32bit   = true;
        break;
      case P108_QUERY_Wh_tot:
        address32 = 0x00;
        is32bit   = true;
        break;
    }

    if (is32bit && P108_data->modbus.process_32b_register(P108_DEV_ID, MODBUS_READ_HOLDING_REGISTERS, address32, value32)) {
      value     = value32 * 10.0f; // 0.01 kWh => Wh
      errorcode = 0;
    }
  }

  if (errorcode == 0) { return value; // DF - not present in P085
  }
  return NAN; // Read error
}

void p108_showValueLoadPage(uint8_t query, struct EventStruct *event) {
  addRowLabel(Plugin_108_valuename(query, true));
  const float value = p108_readValue(query, event);

  if (isValidFloat(value)) {
    addHtml(String(value));
  } else {
    addHtml('-');
  }
}

#endif // ifdef USES_P108
