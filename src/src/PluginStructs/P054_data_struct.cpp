#include "../PluginStructs/P054_data_struct.h"

#ifdef USES_P054

# include <GPIO_Direct_Access.h>

P054_data_struct::P054_data_struct(ESPEasySerialPort port,
                                   int               rxPin,
                                   int               txPin,
                                   int               channels)
  : _size(constrain(channels, 1, P054_MAX_CHANNELS)) {
  _buffer = new (std::nothrow) uint8_t[_size];

  if (nullptr != _buffer) {
    memset(_buffer, 0, _size);
  }

  _serial = new (std::nothrow) ESPeasySerial(port, rxPin, txPin);

  if (nullptr != _serial) {
    beginSerial();
  }
}

P054_data_struct::~P054_data_struct() {
  delete[] _buffer;
  _buffer = nullptr;
  delete _serial;
  _serial = nullptr;
}

void P054_data_struct::beginSerial() {
  # ifdef ESP8266
  _serial->begin(250000, (SerialConfig)SERIAL_8N2);
  # endif // ifdef ESP8266
  # ifdef ESP32
  _serial->begin(250000, SERIAL_8N2);
  # endif // ifdef ESP32
}

bool P054_data_struct::plugin_write(const String& string) {
  if (!isInitialized() || !equals(parseString(string, 1), F("dmx"))) {
    return false;
  }

  bool    success  = false;
  uint8_t paramIdx = 2;
  int     channel  = 1;
  String  param    = parseString(string, paramIdx++);

  while (param.length()) {
    # ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_DEBUG_MORE, param);
    # endif // ifndef BUILD_NO_DEBUG

    if (equals(param, F("log"))) {
      if (loglevelActiveFor(LOG_LEVEL_INFO)) {
        String log = F("DMX  : ");

        for (int i = 0; i < _size; ++i) {
          log += concat(_buffer[i], F(", "));
        }
        addLogMove(LOG_LEVEL_INFO, log);
      }
    }

    else if (equals(param, F("test"))) {
      for (int i = 0; i < _size; ++i) {
        _buffer[i] = rand() & 255;
      }
    }

    else if (equals(param, F("on"))) {
      memset(_buffer, 255, _size);
    }

    else if (equals(param, F("off"))) {
      memset(_buffer, 0, _size);
    }

    else {
      const int index = param.indexOf('=');
      String    paramVal;

      if (index > 0) { // syntax: "<channel>=<value>"
        channel  = param.substring(0, index).toInt();
        paramVal = param.substring(index + 1);
      }
      else {           // syntax: "<value>"
        paramVal = param;
      }

      if ((channel > 0) && (channel <= _size)) {
        _buffer[channel - 1] = constrain(paramVal.toInt(), 0, 255);
      }
      channel++;
    }
    success = true;

    param = parseString(string, paramIdx++);
  }
  return success;
}

void P054_data_struct::sendData(int sendPin) {
  if (!isInitialized()) {
    return;
  }

  // empty serial from prev. transmit
  _serial->flush();

  // send break
  _serial->end();

  // DIRECT_PINMODE_OUTPUT(sendPin); // This shouldn't be needed
  DIRECT_pinWrite(sendPin, LOW);
  delayMicroseconds(120); // 88µs ... inf
  DIRECT_pinWrite(sendPin, HIGH);
  delayMicroseconds(12);  // 8µs ... 1s

  // send DMX data
  beginSerial();
  _serial->write((uint8_t)0); // start uint8_t
  _serial->write(_buffer, _size);
}

#endif // ifdef USES_P054
