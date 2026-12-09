#include "../PluginStructs/P134_data_struct.h"

#ifdef USES_P134

# ifndef LIMIT_BUILD_SIZE
const __FlashStringHelper* toString(A02YYUW_status_e status) {
  switch (status) {
    case A02YYUW_status_e::STATUS_OK: return F("OK");
    case A02YYUW_status_e::STATUS_ERROR_CHECK_SUM: return F("Checksum error");
    case A02YYUW_status_e::STATUS_ERROR_MAX_LIMIT: return F("Distance over max. limit");
    case A02YYUW_status_e::STATUS_ERROR_MIN_LIMIT: return F("Distance under min. limit");
    case A02YYUW_status_e::STATUS_ERROR_SERIAL: return F("Serial communication error");
  }
  return F("Unknown");
}

# endif // ifndef LIMIT_BUILD_SIZE

/**************************************************************************
* Constructor
**************************************************************************/
P134_data_struct::P134_data_struct(uint8_t config_port,
                                   int8_t  config_pin1,
                                   int8_t  config_pin2)
  : _config_port(config_port), _config_pin1(config_pin1), _config_pin2(config_pin2)
{
  const ESPEasySerialPort port = static_cast<ESPEasySerialPort>(_config_port);

  P134_Serial = new (std::nothrow) ESPeasySerial(port, _config_pin1, _config_pin2);

  if (P134_Serial != nullptr) {
    P134_Serial->begin(P134_SERIAL_BAUD_RATE);
    P134_Serial->flush();
    addLog(LOG_LEVEL_INFO, F("A02YYUW: Initialization OK"));
  } else {
    addLog(LOG_LEVEL_ERROR, F("A02YYUW: Initialization FAILED"));
  }
}

/*****************************************************
* Destructor
*****************************************************/
P134_data_struct::~P134_data_struct() {
  delete P134_Serial;
  P134_Serial = nullptr;
}

/*****************************************************
* loop
*****************************************************/
bool P134_data_struct::loop() {
  if (!isInitialized()) {
    return false;
  }
  bool frameReceived = false;

  // The sensor sends a 4-byte frame every 100..300 msec. Reading it here, instead of
  // in plugin_read(), keeps the receive buffer empty: a full buffer drops the new
  // frames and leaves only old ones to read.
  // available() can be expensive on some serial ports, so it is called again only
  // when the bytes it reported have been read.
  int available = P134_Serial->available();

  while (available > 0) {
    if (processByte(P134_Serial->read())) {
      frameReceived = true;
    }
    --available;

    if (available == 0) {
      available = P134_Serial->available();
    }
  }
  return frameReceived;
}

bool P134_data_struct::processByte(uint8_t c) {
  if (_pos >= P134_DISTANCE_DATA_SIZE) {
    _pos = 0; // Should not happen, but never write outside _data
  }

  if ((_pos == 0) && (c != P134_SERIAL_HEAD_DATA)) {
    return false; // Wait for the start of a frame
  }
  _data[_pos++] = c;

  if (_pos < P134_DISTANCE_DATA_SIZE) {
    return false; // Frame not complete yet
  }

  // A complete frame: the next byte starts a new one
  _pos           = 0;
  _lastFrameTime = millis(); // Also for a checksum error: the sensor is sending
  _frameReceived = true;

  if (((_data[0] + _data[1] + _data[2]) & 0xFF) != _data[3]) {
    _status = A02YYUW_status_e::STATUS_ERROR_CHECK_SUM;

    // The low distance byte and the checksum can be 0xFF too, so the frame may
    // have started at one of the bytes just read: resynchronize on it.
    for (uint8_t i = 1; i < P134_DISTANCE_DATA_SIZE; ++i) {
      if ((_pos == 0) && (_data[i] != P134_SERIAL_HEAD_DATA)) {
        continue;
      }
      _data[_pos++] = _data[i];
    }
    return false;
  }

  const uint16_t distance = getUint16FromBigEndianByteStream(&_data[1]);

  if (distance < P134_MIN_DISTANCE) {
    _status = A02YYUW_status_e::STATUS_ERROR_MIN_LIMIT;
  }
  else if (distance > P134_MAX_DISTANCE) {
    _status = A02YYUW_status_e::STATUS_ERROR_MAX_LIMIT;
  } else {
    _status   = A02YYUW_status_e::STATUS_OK;
    _distance = distance;
  }
  return true;
}

/*****************************************************
* plugin_read
*****************************************************/
bool P134_data_struct::plugin_read(struct EventStruct *event)           {
  bool success = false;

  if (isInitialized()) {
    loop(); // Also use the bytes received since the last call

    uint16_t measuredDistance          = _distance;
    A02YYUW_status_e measurementStatus = _status;

    // No recent frame: the sensor is not sending (disconnected, no power)
    if (!_frameReceived || (timePassedSince(_lastFrameTime) > P134_MAX_FRAME_AGE)) {
      measurementStatus = A02YYUW_status_e::STATUS_ERROR_SERIAL;
    }

    if (measurementStatus == A02YYUW_status_e::STATUS_OK) {
      UserVar.setFloat(event->TaskIndex, 0, static_cast<float>(measuredDistance));

      #ifndef BUILD_NO_DEBUG
      if (loglevelActiveFor(LOG_LEVEL_INFO)) {
        addLogMove(LOG_LEVEL_INFO, concat(F("A02YYUW: Distance value = "), static_cast<int>(measuredDistance)));
      }
      #endif // ifndef BUILD_NO_DEBUG
      success = true;
    } else {
      if (loglevelActiveFor(LOG_LEVEL_ERROR)) {
        String log;
        log += concat(F("A02YYUW: Error status = "), static_cast<int>(measurementStatus));
        # ifndef LIMIT_BUILD_SIZE
        log += concat(F(", "), toString(measurementStatus));
        # endif // ifndef LIMIT_BUILD_SIZE
        addLogMove(LOG_LEVEL_ERROR, log);
      }
    }
  }
  return success;
}

#endif // ifdef USES_P134
