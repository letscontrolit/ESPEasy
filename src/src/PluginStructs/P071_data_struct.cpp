#include "../PluginStructs/P071_data_struct.h"

#ifdef USES_P071

P071_data_struct::~P071_data_struct() {
  endRead();
}

bool P071_data_struct::startRead(ESPEasySerialPort port, int8_t rxPin, int8_t txPin) {
  if (isReading()) { return false; }

  _finished    = false;
  _newValues   = false;
  _parityError = false;
  _length      = 0;
  _message[0]  = 0;
  _readStart   = millis();

  _serial = new (std::nothrow) ESPeasySerial(port, rxPin, txPin, false);

  if (_serial == nullptr) { return false; }

  const uint8_t sendmsg1[] = { 175, 163, 177 }; //   /#1 with even parity

  // The request must be sent completely before changing the baudrate, this takes ca. 100 msec
  _serial->begin(300);

  for (uint8_t x = 0; x < sizeof(sendmsg1); ++x) {
    _serial->write(sendmsg1[x]);
  }

  _serial->flush();
  _serial->begin(1200);

  _receiveStart = millis();
  return true;
}

bool P071_data_struct::loop() {
  if (!isReading()) { return false; }

  // Check this before reading, so data that's already received will still be processed
  const bool timeout = timePassedSince(_receiveStart) > P071_READ_TIMEOUT;
  uint8_t    r       = 0;

  while ((_length < P071_MESSAGE_LENGTH) && (r != 0x0A) && _serial->available()) {
    r = _serial->read();

    if (parityError(r)) {
      _parityError = true;
    }
    r                  &= 127; // Mask MSB to remove parity
    _message[_length++] = static_cast<char>(r);
    _message[_length]   = 0;
  }

  if (_length >= P071_MESSAGE_LENGTH) {
    if (_parityError) {
      if (loglevelActiveFor(LOG_LEVEL_INFO)) {
        addLogMove(LOG_LEVEL_INFO, concat(F("ERR(PARITY):"), String(_message)));
      }
    } else {
      parseMessage();
    }
  } else if (r != 0x0A) { // Not the end of a too short message
    if (!timeout) { return false; }

    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(LOG_LEVEL_INFO, concat(F("ERR(TIMEOUT):"), String(_message)));
    }
  }

  endRead();
  _finished = true;
  return true;
}

bool P071_data_struct::getValues(float& energy, float& volume) {
  const bool result = _newValues;

  if (result) {
    energy = _energy;
    volume = _volume;
  }
  _finished  = false;
  _newValues = false;
  return result;
}

void P071_data_struct::endRead() {
  delete _serial;
  _serial = nullptr;
}

void P071_data_struct::parseMessage() {
  // Message has these space separated values:
  // energy, volume, hours, temp. in (/ 100), temp. out (/ 100), temp. diff (/ 100), power (/ 10), flow
  // Only energy and volume are used.
  const char *tmpstr = strtok(_message, " ");

  _energy = tmpstr ? atol(tmpstr) / 3.6 * 1000 : 0; // gives energy in Wh

  tmpstr = tmpstr ? strtok(nullptr, " ") : nullptr;

  _volume    = tmpstr ? atol(tmpstr) : 0; // gives volume in liters
  _newValues = true;

  # ifndef BUILD_NO_DEBUG

  if (loglevelActiveFor(LOG_LEVEL_INFO)) {
    addLogMove(LOG_LEVEL_INFO, strformat(F("Kamstrup  : Heat value: %.3f kWh"), _energy / 1000.0f));
    addLogMove(LOG_LEVEL_INFO, strformat(F("Kamstrup  : Volume value: %.0f Liter"), _volume));
  }
  # endif // ifndef BUILD_NO_DEBUG
}

bool P071_data_struct::parityError(uint8_t input) {
  const bool inputparity = input & 128;
  uint8_t    x           = input & 127;
  uint8_t    parity      = 0;

  while (x != 0) {
    parity ^= x;
    x     >>= 1;
  }

  return (parity & 0x1) != inputparity;
}

#endif // ifdef USES_P071
