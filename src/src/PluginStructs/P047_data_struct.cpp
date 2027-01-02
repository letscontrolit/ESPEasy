#include "../PluginStructs/P047_data_struct.h"


#ifdef USES_P047

// **************************************************************************/
// Constructor
// **************************************************************************/
P047_data_struct::P047_data_struct(uint8_t address,
                                   uint8_t model) :
  _address(address), _model(static_cast<P047_SensorModels>(model)) {
  if (loglevelActiveFor(LOG_LEVEL_INFO)) {
    addLog(LOG_LEVEL_INFO,
           strformat(F("SoilMoisture: Initializing sensor: %s, version: 0x%x"), FsP(toString(_model)), getVersion()));
  }
}

const __FlashStringHelper* toString(P047_SensorModels sensor) {
  switch (sensor) {
    case P047_SensorModels::CatnipMiceuz: return F("Catnip electronics/miceuz");
    case P047_SensorModels::BeFlE: return F("BeFlE v2.2");
    # if P047_FEATURE_ADAFRUIT
    case P047_SensorModels::Adafruit: return F("Adafruit (4026)");
    # endif // if P047_FEATURE_ADAFRUIT
    # if P047_FEATURE_BEFLE_V3
    case P047_SensorModels::BeFlEv3: return F("BeFlE v3.x");
    # endif // if P047_FEATURE_BEFLE_V3
  }
  return F("");
}

// **************************************************************************/
// PLUGIN_READ
// **************************************************************************/
bool P047_data_struct::plugin_read(struct EventStruct *event) {
  bool success = false;

  if (P047_SENSOR_SLEEP && (P047_ReadMode::ReadStarted != _readMode)) {
    // wake sensor when not reading
    setToSleep(false);   // Wake sensor
    delayBackground(20); // Seems acceptable to have this relatively short delay
    # ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_DEBUG, F("SoilMoisture->wake"));
    # endif // ifndef BUILD_NO_DEBUG
  }

  switch (_readMode) {
    case P047_ReadMode::NotReading:
    {
      if (P047_CHECK_VERSION) {
        // get sensor version to check if sensor is present
        _sensorVersion = getVersion();

        if (!((_sensorVersion == 0x22) || (_sensorVersion == 0x23) || (_sensorVersion == 0x24) || (_sensorVersion == 0x25) ||
              (_sensorVersion == 0x26))) {
          // invalid sensor
          addLog(LOG_LEVEL_ERROR, F("SoilMoisture: Bad Version, no Sensor?"));
          resetSensor();
        }
      }

      // check if we want to change the sensor address
      if (P047_CHANGE_ADDR && (P047_I2C_ADDR != P047_NEW_ADDR) && (0 != P047_NEW_ADDR)) {
        if (loglevelActiveFor(LOG_LEVEL_INFO)) {
          addLog(LOG_LEVEL_INFO, strformat(F("SoilMoisture: Change Address: 0x%02x -> 0x%02x"), P047_I2C_ADDR, P047_NEW_ADDR));
        }

        if (changeAddress(P047_NEW_ADDR)) {
          P047_I2C_ADDR = P047_NEW_ADDR;
        }
        P047_CHANGE_ADDR = false;
      }

      // start light measurement
      startMeasure();

      _readMode = P047_ReadMode::ReadStarted;

      // 2 s delay ...we need this delay, otherwise we get only the last reading...
      // delayBackground(2000);
      // Schedule the next task-run 2 seconds from now
      Scheduler.schedule_task_device_timer(event->TaskIndex, millis() + 2000);
      break;
    }

    case P047_ReadMode::ReadStarted:
    {
      if (measurementReady()) {
        # if P047_FEATURE_ADAFRUIT

        // Define range
        float moisture_min = 1.0f;
        float moisture_max = 800.0f;

        if (P047_MODEL_ADAFRUIT == _model) {
          moisture_min = 200.0f;
          moisture_max = 2000.0f;
        }
        # else // if P047_FEATURE_ADAFRUIT

        // Define range
        const float moisture_min = 1.0f;
        const float moisture_max = 800.0f;
        # endif // if P047_FEATURE_ADAFRUIT

        // Get the values
        const float temperature = readTemperature();
        const float moisture    = readMoisture();
        const float light       = readLight();

        if ((temperature > 100.0f) || (temperature < -40.0f) ||
            (moisture > moisture_max) || (moisture < moisture_min) ||
            (light > 65535.0f) || (light < 0.0f)) {
          addLog(LOG_LEVEL_INFO, F("SoilMoisture: Bad Reading, resetting Sensor..."));
          resetSensor();
        }
        else
        {
          UserVar.setFloat(event->TaskIndex, 0, temperature);
          UserVar.setFloat(event->TaskIndex, 1, moisture);
          UserVar.setFloat(event->TaskIndex, 2, light);

          #ifndef BUILD_NO_DEBUG
          if (loglevelActiveFor(LOG_LEVEL_INFO)) {
            String log = strformat(F("SoilMoisture: Address: 0x%02x"), P047_I2C_ADDR);

            if (P047_CHECK_VERSION) {
              log += strformat(F(" Version: 0x%02x"), _sensorVersion);
            }
            addLogMove(LOG_LEVEL_INFO, log);
            addLogMove(LOG_LEVEL_INFO, concat(F("SoilMoisture: Temperature: "), formatUserVarNoCheck(event, 0)));
            addLogMove(LOG_LEVEL_INFO, strformat(F("SoilMoisture: Moisture: %.0f"), moisture));

            if (P047_MODEL_CATNIP == _model) {
              addLogMove(LOG_LEVEL_INFO, concat(F("SoilMoisture: Light: "), formatUserVarNoCheck(event, 2)));
            }
          }
          #endif // ifndef BUILD_NO_DEBUG

          if (P047_SENSOR_SLEEP) {
            // send sensor to sleep
            setToSleep(true);
            # ifndef BUILD_NO_DEBUG
            addLog(LOG_LEVEL_DEBUG, F("SoilMoisture->sleep"));
            # endif // ifndef BUILD_NO_DEBUG
          }
          success = true;
        }
        _readMode = P047_ReadMode::NotReading;
      } else {
        // Still busy, a light measurement takes longer when it is dark, try again 1 second from now
        Scheduler.schedule_task_device_timer(event->TaskIndex, millis() + 1000);
      }

      break;
    }
  }
  return success;
}

// **************************************************************************/
// Read temperature
// **************************************************************************/
float P047_data_struct::readTemperature() {
  if (P047_MODEL_CATNIP == _model) {
    return I2C_readS16_reg(_address, P047_CATNIP_GET_TEMPERATURE) / 10.0f;
  } else if (P047_MODEL_BEFLE == _model
             # if P047_FEATURE_BEFLE_V3
             || P047_MODEL_BEFLE_V3 == _model
             # endif // if P047_FEATURE_BEFLE_V3
             ) {
    return static_cast<float>(I2C_read8_reg(_address, P047_BEFLE_GET_TEMPERATURE));
    # if P047_FEATURE_ADAFRUIT
  } else if (P047_MODEL_ADAFRUIT == _model) {
    uint8_t buf[4]{};
    bool    isOk;
    const uint8_t toRead = 4;

    I2C_write8_reg(_address, P047_ADAFRUIT_STATUS_BASE, P047_ADAFRUIT_GET_TEMPERATURE);
    delayMicroseconds(1000);

    if (Wire.requestFrom(_address, toRead) == toRead) {
      for (uint8_t b = 0; b < toRead; ++b) {
        buf[b] = Wire.read();
      }
    }
    // TODO TD-er: const int32_t rTemp = getUlFromBigEndianByteStream(buf, 4);
    const int32_t rTemp = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
                          ((uint32_t)buf[2] << 8) | (uint32_t)buf[3];

    return (1.0 / (1UL << 16)) * rTemp;
    # endif // if P047_FEATURE_ADAFRUIT
  }
  return -273.15f; // 0 K = error
}

// **************************************************************************/
// Read light
// **************************************************************************/
float P047_data_struct::readLight() {
  if (P047_MODEL_CATNIP == _model) {
    return I2C_read16_reg(_address, P047_CATNIP_GET_LIGHT);
  }

  // Not supported by BeFlE or Adafruit sensors
  return 0.0f;
}

// **************************************************************************/
// Read moisture
// **************************************************************************/
unsigned int P047_data_struct::readMoisture() {
  if (P047_MODEL_CATNIP == _model) {
    return I2C_read16_reg(_address, P047_CATNIP_GET_CAPACITANCE);
  } else if (P047_MODEL_BEFLE == _model
             # if P047_FEATURE_BEFLE_V3
             || P047_MODEL_BEFLE_V3 == _model
             # endif // if P047_FEATURE_BEFLE_V3
             ) {
    return I2C_read16_reg(_address, P047_BEFLE_GET_CAPACITANCE) >> 8; // Get averaged value
    # if P047_FEATURE_ADAFRUIT
  } else if (P047_MODEL_ADAFRUIT == _model) {
    uint8_t  p    = 0;
    uint16_t ret  = 65535;
    bool     isOk = false;

    for (uint8_t retry = 0; retry < 5; ++retry) {
      I2C_write8_reg(_address, P047_ADAFRUIT_TOUCH_BASE, P047_ADAFRUIT_GET_CAPACITANCE + p);
      delayMicroseconds(3000 + retry * 1000);

      ret = I2C_read16(_address, &isOk);

      if (isOk) {
        break;
      }
    }
    return ret;

    # endif // if P047_FEATURE_ADAFRUIT
  }
  return 0;
}

// Read Sensor Version
uint32_t P047_data_struct::getVersion() {
  if (P047_MODEL_CATNIP == _model) {
    return I2C_read8_reg(_address, P047_CATNIP_GET_VERSION);
    # if P047_FEATURE_ADAFRUIT
  } else if (P047_MODEL_ADAFRUIT == _model) {
    uint8_t buf[4]{};
    bool    isOk         = false;
    const uint8_t toRead = 4;

    I2C_write8_reg(_address, P047_ADAFRUIT_STATUS_BASE, P047_ADAFRUIT_GET_VERSION);

    if (Wire.requestFrom(_address, toRead) == toRead) {
      for (uint8_t b = 0; b < toRead; ++b) {
        buf[b] = Wire.read();
      }
    }
    // TODO TD-er: uint32_t ret = getUlFromBigEndianByteStream(buf, 4);
    uint32_t ret = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
                   ((uint32_t)buf[2] << 8) | (uint32_t)buf[3];
    return ret;
    # endif // if P047_FEATURE_ADAFRUIT
    # if P047_FEATURE_BEFLE_V3
  } else if (P047_MODEL_BEFLE_V3 == _model) {
    uint8_t buf[4]{};

    I2C_write8(_address, P047_BEFLE_V3_GET_VERSION);
    delay(1);

    if (Wire.requestFrom(_address, 4) == 4) {
      for (int b = 0; b < 4; ++b) {
        buf[b] = Wire.read();
      }
    }

    if ((buf[0] == 0x76) /*'v'*/ && (buf[2] == 0x2E) /*'.'*/) {                      // Returns "v3.4" for version 3.4
      uint32_t ret = (((uint32_t)buf[1] - 0x30) * 0x10) | ((uint32_t)buf[3] - 0x30); // Return 0x34 for 3.4
      return ret;
    } else {
      return 0x22;                                                                   // Fallback to HW version 2.2
    }
    # endif // if P047_FEATURE_ADAFRUIT
  }

  // Not supported by BeFlE v2 sensor
  return 0;
}

/*----------------------------------------------------------------------*
* Change I2C address of the sensor to the provided address (1..127)    *
* and do a reset after it in order for the new address to become       *
* effective if second parameter is true.                               *
* Method returns true if the new address is set successfully on sensor.*
*----------------------------------------------------------------------*/
bool P047_data_struct::changeAddress(uint8_t new_i2cAddr) {
  uint8_t command   = 0;
  uint8_t sendValue = new_i2cAddr; // Some models need a shifted address

  if (P047_MODEL_CATNIP == _model) {
    command = P047_CATNIP_SET_ADDRESS;
  } else
  if (P047_MODEL_BEFLE == _model) {
    command   = P047_BEFLE_SET_ADDRESS;
    sendValue = (new_i2cAddr << 1) & 0xFE;
    # if P047_FEATURE_ADAFRUIT
  } else
  if (P047_MODEL_ADAFRUIT == _model) {
    return true; // Is set in hardware
    # endif // if P047_FEATURE_ADAFRUIT
    # if P047_FEATURE_BEFLE_V3
  } else
  if (P047_MODEL_BEFLE_V3 == _model) {
    command   = P047_BEFLE_SET_ADDRESS;
    sendValue = (new_i2cAddr << 1) & 0xFE;
    # endif // if P047_FEATURE_BEFLE_V3
  }
  I2C_write8_reg(_address, command, sendValue);
  I2C_write8_reg(_address, command, sendValue);

  if (resetSensor()) {
    delayBackground(1000); // FIXME TD-er: Why is this blocking call needed?
  }
  _address = new_i2cAddr;
  return checkAddress(new_i2cAddr);
}

bool P047_data_struct::checkAddress(uint8_t new_i2cAddr) {
  if (P047_MODEL_CATNIP == _model) {
    return I2C_read8_reg(_address, P047_CATNIP_GET_ADDRESS) == new_i2cAddr;
  }

  // Not supported by BeFlE or Adafruit sensors
  return true;
}

// **************************************************************************/
// Reset sensor
// **************************************************************************/
bool P047_data_struct::resetSensor() {
  if (P047_MODEL_CATNIP == _model) {
    I2C_write8(_address, P047_CATNIP_RESET);
    return true;
  }

  // Not supported by BeFlE or Adafruit sensors
  return false;
}

void P047_data_struct::setToSleep(bool sleep) {
  if ((P047_MODEL_CATNIP == _model)) {
    if (sleep) {
      I2C_write8(_address, P047_CATNIP_SLEEP);
    } else {
      getVersion(); // Standard method to wake the sensor
    }
    # if P047_FEATURE_BEFLE_V3
  } else
  if (P047_MODEL_BEFLE_V3 == _model) {
    I2C_write8_reg(_address, P047_BEFLE_V3_SLEEP, sleep); // Set low-power mode
    # endif // if P047_FEATURE_BEFLE_V3
  }

  // Not supported by BeFlE v2 or Adafruit sensors
}

void P047_data_struct::startMeasure() {
  if (P047_MODEL_CATNIP == _model) {
    I2C_write8(_address, P047_CATNIP_MEASURE_LIGHT);
    # if P047_FEATURE_BEFLE_V3
  } else
  if (P047_MODEL_BEFLE_V3 == _model) {
    I2C_write8_reg(_address, P047_BEFLE_V3_START_MEASURE, 100); // Read 100 samples
    # endif // if P047_FEATURE_BEFLE_V3
  }

  // Not supported by BeFlE v2 or Adafruit sensors
}

/**
 * Check if a measurement is available
 */
bool P047_data_struct::measurementReady() {
  if (P047_MODEL_CATNIP == _model) {
    const uint8_t status = I2C_read8_reg(_address, P047_CATNIP_GET_BUSY);
    return status == 0;
    # if P047_FEATURE_BEFLE_V3
  } else
  if (P047_MODEL_BEFLE_V3 == _model) {
    const uint8_t status = I2C_read8_reg(_address, P047_BEFLE_V3_GET_BUSY);
    return (status & 0x01) == 0;
    # endif // if P047_FEATURE_BEFLE_V3
  }

  // Not supported by BeFlE v2 or Adafruit sensors
  return true;
}

#endif // ifdef USES_P047
