#include "../PluginStructs/P020_data_struct.h"

#ifdef USES_P020

# include "../ESPEasyCore/Serial.h"
# include "../../ESPEasy/net/ESPEasyNetwork.h"

# include "../Globals/EventQueue.h"

# include "../Helpers/ESPEasy_Storage.h"
# include "../Helpers/Misc.h"

P020_Task::P020_Task(struct EventStruct *event) : _taskIndex(event->TaskIndex) {
  if (P020_GET_LED_ENABLED) {
    _ledPin = P020_LED_PIN; // Default pin (12) is already initialized in P020_Task
  }
  _ledEnabled   = P020_GET_LED_ENABLED == 1;
  _ledInverted  = P020_GET_LED_INVERTED == 1;
  _space        = static_cast<char>(P020_REPLACE_SPACE);
  _newline      = static_cast<char>(P020_REPLACE_NEWLINE);
  _port         = static_cast<ESPEasySerialPort>(CONFIG_PORT);
  _serialId     = P020_GET_EVENT_SERIAL_ID;
  _appendTaskId = P020_GET_APPEND_TASK_ID;
  _rxBufferSize = P020_RX_BUFFER;
  _eventAsHex   = P020_GET_EVENT_AS_HEX;
  # if P020_USE_PROTOCOL
  _protocol = static_cast<P020_Protocol_e>(P020_GET_PROTOCOL);
  _udpport  = P020_GET_SERVER_PORT;
  # endif // if P020_USE_PROTOCOL
  clearBuffer(); // Depends on _rxBufferSize
}

P020_Task::~P020_Task() {
  if (ser2netServer != nullptr) {
    delete ser2netServer;
    ser2netServer = nullptr;
  }
  # if P020_USE_PROTOCOL

  if (ser2netUdp != nullptr) {
    delete ser2netUdp;
    ser2netUdp = nullptr;
  }
  # endif // if P020_USE_PROTOCOL

  if (ser2netSerial != nullptr) {
    delete ser2netSerial;
    ser2netSerial = nullptr;
  }
}

bool P020_Task::serverActive(WiFiServer *server) {
# if defined(ESP8266)
  return nullptr != server && server->status() != CLOSED;
# elif defined(ESP32)
  return nullptr != server && *server;
# endif // if defined(ESP8266)
}

void P020_Task::startServer(uint16_t portnumber) {
  # if P020_USE_PROTOCOL

  if ((P020_Protocol_e::TCP == _protocol) || (P020_Protocol_e::TCP_UDP == _protocol))
  # endif // if P020_USE_PROTOCOL
  {
    if ((gatewayPort == portnumber) && serverActive(ser2netServer)) {
      // server is already listening on this port
      return;
    }
    stopServer();
    gatewayPort   = portnumber;
    ser2netServer = new (std::nothrow) WiFiServer(portnumber);

    if ((nullptr != ser2netServer) && ESPEasy::net::NetworkConnected(true)) {
      ser2netServer->begin();

      if (serverActive(ser2netServer)) {
        addLog(LOG_LEVEL_INFO, concat(F("Ser2Net: WiFi server started at port "), portnumber));
      } else {
        addLog(LOG_LEVEL_ERROR, strformat(F("Ser2Net: WiFi server start FAILED at port %d, retrying..."), portnumber));
      }
    }
  }
  # if P020_USE_PROTOCOL

  if ((P020_Protocol_e::UDP == _protocol) || (P020_Protocol_e::TCP_UDP == _protocol)) {
    ser2netUdp = new (std::nothrow) WiFiUDP();
  }
  # endif // if P020_USE_PROTOCOL
}

void P020_Task::checkServer() {
  if ((nullptr != ser2netServer) && !serverActive(ser2netServer) && ESPEasy::net::NetworkConnected()) {
    ser2netServer->close();
    ser2netServer->begin();

    if (serverActive(ser2netServer)) {
      addLog(LOG_LEVEL_INFO, F("Ser2Net: WiFi server started"));
    }
  }
  # if P020_USE_PROTOCOL

  if ((nullptr != ser2netUdp) && !_udpInit && ESPEasy::net::NetworkConnected()) {
    _udpInit = true; // Init only once

    if (ser2netUdp->begin(_udpport) == 0) {
      if (loglevelActiveFor(LOG_LEVEL_ERROR)) {
        addLog(LOG_LEVEL_ERROR, concat(F("Ser2Net: Cannot bind UDP at port "), _udpport));
      }
    } else {
      if (loglevelActiveFor(LOG_LEVEL_INFO)) {
        addLog(LOG_LEVEL_INFO, concat(F("Ser2Net: UDP receiver started at port "), _udpport));
      }
    }
  }
  # endif // if P020_USE_PROTOCOL
}

void P020_Task::stopServer() {
  if (nullptr != ser2netServer) {
    if (ser2netClient) { ser2netClient.stop(); }
    clientConnected = false;
    ser2netServer->close();
    addLog(LOG_LEVEL_INFO, F("Ser2Net: WiFi server closed"));
    delete ser2netServer;
    ser2netServer = nullptr;
  }
  # if P020_USE_PROTOCOL

  if (nullptr != ser2netUdp) {
    ser2netUdp->stop();
    addLog(LOG_LEVEL_INFO, F("Ser2Net: UDP receiver stopped"));
    delete ser2netUdp;
    ser2netUdp = nullptr;
  }
  # endif // if P020_USE_PROTOCOL
}

bool P020_Task::hasClientConnected() {
  if ((nullptr != ser2netServer) && ser2netServer->hasClient())
  {
    if (ser2netClient) { ser2netClient.stop(); }
    # if ESP_IDF_VERSION_MAJOR >= 5
    ser2netClient = ser2netServer->accept();
    # else // if ESP_IDF_VERSION_MAJOR >= 5
    ser2netClient = ser2netServer->available();
    # endif // if ESP_IDF_VERSION_MAJOR >= 5

    # ifdef MUSTFIX_CLIENT_TIMEOUT_IN_SECONDS

    // See: https://github.com/espressif/arduino-esp32/pull/6676
    ser2netClient.setTimeout((CONTROLLER_CLIENTTIMEOUT_DFLT + 500) / 1000); // in seconds!!!!
    Client *pClient = &ser2netClient;
    pClient->setTimeout(CONTROLLER_CLIENTTIMEOUT_DFLT);
    # else // ifdef MUSTFIX_CLIENT_TIMEOUT_IN_SECONDS
    ser2netClient.setTimeout(CONTROLLER_CLIENTTIMEOUT_DFLT); // in msec as it should be!
    # endif // ifdef MUSTFIX_CLIENT_TIMEOUT_IN_SECONDS

    sendConnectedEvent(true);
    addLog(LOG_LEVEL_INFO, F("Ser2Net: Client connected!"));
  }

  if (ser2netClient.connected())
  {
    clientConnected = true;
  }
  else
  {
    if (clientConnected) // there was a client connected before...
    {
      clientConnected = false;
      sendConnectedEvent(false);
      addLog(LOG_LEVEL_INFO, F("Ser2Net: Client disconnected!"));
    }
  }
  return clientConnected;
}

void P020_Task::discardClientIn() {
  // flush all data received from the WiFi gateway
  // as a P1 meter does not receive data
  while (ser2netClient.available()) {
    ser2netClient.read();
  }
}

void P020_Task::clearBuffer() {
  free_string(serial_buffer);
  _maxDataGramSize = serial_processing == P020_Events::P1WiFiGateway
                    ? P020_P1_DATAGRAM_MAX_SIZE
                    : _rxBufferSize;
  serial_buffer.reserve(_maxDataGramSize);
}

void P020_Task::serialBegin(const ESPEasySerialPort port, int16_t rxPin, int16_t txPin, uint32_t baud, uint8_t config) {
  serialEnd();

  if (ESPEasySerialPort::not_set != port) {
    ser2netSerial = new (std::nothrow) ESPeasySerial(port, rxPin, txPin);

    if (nullptr != ser2netSerial) {
      # if defined(ESP8266)
      ser2netSerial->begin(baud, (SerialConfig)config);
      # elif defined(ESP32)
      ser2netSerial->begin(baud, config);
      # endif // if defined(ESP8266)
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_DEBUG, F("Ser2Net: Serial opened"));
      # endif // ifndef BUILD_NO_DEBUG
    }
  }
}

void P020_Task::serialEnd() {
  if (nullptr != ser2netSerial) {
    delete ser2netSerial;
    clearBuffer();
    ser2netSerial = nullptr;
    # ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_DEBUG, F("Ser2Net: Serial closed"));
    # endif // ifndef BUILD_NO_DEBUG
  }
}

void P020_Task::handleClientIn(struct EventStruct *event) {
  # if P020_USE_PROTOCOL

  if (((P020_Protocol_e::TCP == _protocol) || (P020_Protocol_e::TCP_UDP == _protocol)) &&
      (nullptr != ser2netServer))
  # endif // if P020_USE_PROTOCOL
  {
    int count = ser2netClient.available();

    if (count > 0) {
      constexpr int blockSize = 128; // Use small blocks, to not use too much stack
      uint8_t net_buf[blockSize];
      int     bytes_read = 0;

      if (count > static_cast<int>(_maxDataGramSize)) { count = _maxDataGramSize; }

      while (bytes_read < count) {
        const int block_read = ser2netClient.read(net_buf, std::min(count - bytes_read, blockSize));

        if (block_read <= 0) { break; } // Nothing read, or an error
        ser2netSerial->write(net_buf, block_read);
        bytes_read += block_read;
      }

      if (bytes_read > 0) {
        # ifndef LIMIT_BUILD_SIZE

        if (loglevelActiveFor(LOG_LEVEL_INFO)) {
          addLog(LOG_LEVEL_INFO, strformat(F("Ser2Net: Passing through %d bytes from %s to serial."), bytes_read, FsP(F("TCP"))));
        }
        # endif // ifndef LIMIT_BUILD_SIZE
        ser2netSerial->flush();           // Waits for the transmission of outgoing serial data to
      }

      while (ser2netClient.available()) { // flush overflow data if available
        ser2netClient.read();
      }
      delay(0);
    }
  }
  # if P020_USE_PROTOCOL

  if (((P020_Protocol_e::UDP == _protocol) || (P020_Protocol_e::TCP_UDP == _protocol)) &&
      (nullptr != ser2netUdp)) {
    const int packetSize = ser2netUdp->parsePacket();

    if (packetSize > 0) {
      std::vector<uint8_t> packetBuffer;
      packetBuffer.resize(packetSize + 1);

      if (packetBuffer.size() >= static_cast<size_t>(packetSize)) {
        memset(&packetBuffer[0], 0, packetSize + 1);
        const int bytes_read = ser2netUdp->read(&packetBuffer[0], packetSize);

        if (bytes_read > 0) {
          #  ifndef LIMIT_BUILD_SIZE

          if (loglevelActiveFor(LOG_LEVEL_INFO)) {
            addLog(LOG_LEVEL_INFO, strformat(F("Ser2Net: Passing through %d bytes from %s to serial."), bytes_read, FsP(F("UDP"))));
          }
          #  endif // ifndef LIMIT_BUILD_SIZE
          ser2netSerial->write(&packetBuffer[0], bytes_read);
          ser2netSerial->flush();

          while (ser2netUdp->available()) {
            ser2netUdp->read();
          }
        }
      }
      delay(0);
    }
  }
  # endif // if P020_USE_PROTOCOL
}

void P020_Task::handleSerialIn(struct EventStruct *event) {
  if (nullptr == ser2netSerial) { return; }
  int  RXWait    = P020_RX_WAIT;
  int  timeOut   = RXWait;
  int  maxExtend = 5;
  bool done      = false;
  char ch;

  do
  {
    if (ser2netSerial->available()) {
      if ((serial_processing != P020_Events::P1WiFiGateway) // P1 handling without this check
          && (serial_buffer.length() > static_cast<size_t>(P020_RX_BUFFER))) {
        # ifndef BUILD_NO_DEBUG
        addLog(LOG_LEVEL_DEBUG, F("Ser2Net: Error: Buffer overflow, discarded input."));
        # endif // ifndef BUILD_NO_DEBUG
        ser2netSerial->read();
      }
      else {
        if (_ledEnabled) {
          digitalWrite(_ledPin, _ledInverted ? 0 : 1);
        }

        ch = static_cast<char>(ser2netSerial->read());

        if (serial_processing == P020_Events::P1WiFiGateway) {
          done = handleP1Char(ch);
        } else {
          addChar(ch);
        }

        if (_ledEnabled) {
          digitalWrite(_ledPin, _ledInverted ? 1 : 0);
        }
      }

      if (done) {
        break;
      }
      timeOut = RXWait; // if serial received, reset timeout counter
    } else {
      if (timeOut <= 0) {
        if ((RXWait > 0) && (serial_processing == P020_Events::P1WiFiGateway) &&
            ((_state == ParserState::READING) ||
             (_state == ParserState::CHECKSUM)) &&
            (maxExtend > 0)) {
          timeOut = RXWait;
          maxExtend--;
        } else {
          break;
        }
      }
      delay(1);
      --timeOut;
    }
  } while (true);

  if (serial_buffer.length() > 0) {
    if (ser2netClient.connected()) { // Only send out if a client is connected
      if ((serial_processing == P020_Events::P1WiFiGateway) && !serial_buffer.endsWith(F("\r\n"))) {
        serial_buffer += F("\r\n");
      }

      // Might include non-printable characters, so use write instead of print
      ser2netClient.write(reinterpret_cast<const uint8_t *>(serial_buffer.c_str()), serial_buffer.length());
    }

    blinkLED();

    rulesEngine(serial_buffer, event);
    ser2netClient.PR_9453_FLUSH_TO_CLEAR();
    clearBuffer();
    # ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_DEBUG, F("Ser2Net: data sent!"));
    # endif // ifndef BUILD_NO_DEBUG
  } // done
}

void P020_Task::discardSerialIn() {
  if (nullptr != ser2netSerial) {
    while (ser2netSerial->available()) {
      ser2netSerial->read();
    }
  }
}

// We can also use the rules engine for local control!
void P020_Task::rulesEngine(const String& message, struct EventStruct *event) {
  if (!Settings.UseRules || message.isEmpty() || (P020_Events::None == serial_processing)) { return; }
  int NewLinePos    = 0;
  uint16_t StartPos = 0;
  # if FEATURE_STRING_VARIABLES
  bool eventSent = false;
  # endif // if FEATURE_STRING_VARIABLES

  NewLinePos = handleMultiLine ? message.indexOf('\n', StartPos) : message.length();

  do
  {
    if (NewLinePos < 0) {
      NewLinePos = message.length();
    }

    String eventString;

    // Remove preceeding CR also
    if ((message[NewLinePos] == '\n') && (message[NewLinePos - 1] == '\r')) {
      NewLinePos--;
    }

    switch (serial_processing)
    {
      case P020_Events::None:
        break;
      case P020_Events::Generic: // Generic
      {
        if (NewLinePos > StartPos) {
          eventString = '!';     // F("!Serial");

          if (_serialId) {
            eventString += ESPEasySerialPort_toString(_port, true);
          } else {
            eventString += F("Serial");
          }

          if (_appendTaskId) {
            eventString += (_taskIndex + 1);
          }
          eventString += '#';

          if (_eventAsHex) {
            eventString += F("0x");
            eventString += formatToHex_array(reinterpret_cast<const uint8_t *>(message.substring(StartPos, NewLinePos).c_str()),
                                             NewLinePos - StartPos);
          } else {
            eventString += message.substring(StartPos, NewLinePos);
          }
        }
        break;
      }
      case P020_Events::RFLink: // RFLink
      {
        StartPos += 6;          // RFLink, strip 20;xx; from incoming message

        if (((NewLinePos - StartPos) >= 8) &&
            message.substring(StartPos, StartPos + 8)
            .startsWith(F("ESPEASY"))) { // Special treatment for gpio values, strip unneeded parts...
          StartPos   += 8;               // Strip "ESPEASY;"
          eventString = F("RFLink");
        } else {
          eventString = F("!RFLink");    // default event as it comes in, literal match needed in rules, using '!'
        }

        if (_appendTaskId) {
          eventString += (_taskIndex + 1);
        }
        eventString += '#';

        if (NewLinePos > StartPos) {
          eventString += message.substring(StartPos, NewLinePos);
        }
        eventQueue.addMove(std::move(eventString));
        # if FEATURE_STRING_VARIABLES
        eventSent = true;
        # endif // if FEATURE_STRING_VARIABLES
        break;
      }
      case P020_Events::P1WiFiGateway: // P1 WiFi Gateway
        eventString  = getTaskDeviceName(_taskIndex);
        eventString += F("#Data");

        if (_P1EventData) {
          eventString += '=';
          eventString += message;         // Include entire message, may cause memory overflow!
          eventString.replace('\n', ','); // Make it a single line, comma-separated, as much as possible
          remove(eventString, '\r');      // We don't need no st*n carriage returns :)
        }
        break;
    } // switch

    // Skip CR/LF
    StartPos = NewLinePos; // Continue after what was already handled

    while (StartPos < message.length() && (message[StartPos] == '\n' || message[StartPos] == '\r')) {
      StartPos++;
    }

    if (!eventString.isEmpty()) {
      eventQueue.add(eventString);
      # if FEATURE_STRING_VARIABLES
      eventSent = true;
      # endif // if FEATURE_STRING_VARIABLES
    }
    NewLinePos = message.indexOf('\n', StartPos);

    if (handleMultiLine && (NewLinePos < 0)) {
      NewLinePos = message.length();
    }
  } while (handleMultiLine && NewLinePos > StartPos);

  # if FEATURE_STRING_VARIABLES

  if (eventSent) {
    sendData(event); // Send derived values
  }
  # endif // if FEATURE_STRING_VARIABLES
}

bool P020_Task::isInit() const {
  return (nullptr != ser2netServer
          # if P020_USE_PROTOCOL
          || nullptr != ser2netUdp
          # endif // if P020_USE_PROTOCOL
          ) && nullptr != ser2netSerial;
}

void P020_Task::sendConnectedEvent(bool connected) { eventQueue.add(_taskIndex, F("Client"), (connected ? 1 : 0)); }

void P020_Task::blinkLED() {
  if (_ledEnabled) {
    _blinkLEDStartTime = millis();
    digitalWrite(_ledPin, _ledInverted ? 0 : 1);
  }
}

void P020_Task::checkBlinkLED() {
  if (_ledEnabled && (_blinkLEDStartTime > 0) && (timePassedSince(_blinkLEDStartTime) >= 500)) {
    digitalWrite(_ledPin, _ledInverted ? 1 : 0);
    _blinkLEDStartTime = 0;
  }
}

void P020_Task::addChar(char ch) {
  if ((ch == 0x20) && (_space > 0)) { ch = _space; }

  if (_newline > 0) {
    if (ch == '\n') { ch = _newline; }

    if (ch == '\r') { return; } // Ignore CR if LF is replaced
  }

  serial_buffer += ch;
}

/*  checkDatagram
    checks whether the P020_CHECKSUM of the data received from P1 matches the P020_CHECKSUM
    attached to the telegram
 */
bool P020_Task::checkDatagram() const {
  int endChar = serial_buffer.length() - 1;

  if (_CRCcheck) {
    endChar -= P020_CHECKSUM_LENGTH;
  }

  if ((endChar < 0) || (serial_buffer[0] != P020_DATAGRAM_START_CHAR) ||
      (serial_buffer[endChar] != P020_DATAGRAM_END_CHAR)) {
    return false;
  }

  if (!_CRCcheck) {
    return true;
  }

  const int checksumStartIndex = endChar + 1;

  # if PLUGIN_020_DEBUG

  for (unsigned int cnt = 0; cnt < serial_buffer.length(); ++cnt) {
    serialPrint(serial_buffer.substring(cnt, 1));
  }
  # endif // if PLUGIN_020_DEBUG

  // calculate the CRC and check if it equals the hexadecimal one attached to the datagram
  unsigned int crc = CRC16(serial_buffer, checksumStartIndex);
  return strtoul(serial_buffer.substring(checksumStartIndex).c_str(), nullptr, 16) == crc;
}

/*
   CRC16
      based on code written by Jan ten Hove
     https://github.com/jantenhove/P1-Meter-ESP8266
 */
unsigned int P020_Task::CRC16(const String& buf, int len) {
  unsigned int crc = 0;

  for (int pos = 0; pos < len; ++pos) {
    crc ^= static_cast<const unsigned int>(buf[pos]); // XOR byte into least sig. byte of crc

    for (int i = 8; i != 0; --i) {                    // Loop over each bit
      if ((crc & 0x0001) != 0) {                      // If the LSB is set
        crc >>= 1;                                    // Shift right and XOR 0xA001
        crc  ^= 0xA001;
      } else {                                        // Else LSB is not set
        crc >>= 1;                                    // Just shift right
      }
    }
  }

  return crc;
}

/*
   validP1char
       Checks if the character is valid as part of the P1 datagram contents and/or checksum.
       Returns false on a datagram start ('/'), end ('!') or invalid character
 */
bool P020_Task::validP1char(char ch) {
  return
    isAlphaNumeric(ch) ||
    ch == '.' ||
    ch == ' ' ||
    ch == '\\' || // Single backslash, but escaped in C++
    ch == '\r' ||
    ch == '\n' ||
    ch == '(' ||
    ch == ')' ||
    ch == '-' ||
    ch == '*' ||
    ch == ':' ||
    ch == '_';
}

bool P020_Task::handleP1Char(char ch) {
  if (serial_buffer.length() >= _maxDataGramSize - 2) { // room for cr/lf
    # ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_DEBUG, F("P1   : Error: Buffer overflow, discarded input."));
    # endif // ifndef BUILD_NO_DEBUG
    _state = ParserState::WAITING; // reset
  }
  ch &= 0x7F;                      // Strip off occasional 8th bit for now

  bool done    = false;
  bool invalid = false;

  switch (_state)
  {
    case ParserState::WAITING:

      if (ch == P020_DATAGRAM_START_CHAR)  {
        clearBuffer();
        addChar(ch);
        _state = ParserState::READING;
      } // else ignore data
      break;
    case ParserState::READING:

      if (validP1char(ch)) {
        addChar(ch);
      } else if (ch == P020_DATAGRAM_END_CHAR) {
        addChar(ch);

        if (_CRCcheck) {
          checkI = 0;
          _state = ParserState::CHECKSUM;
        } else {
          done = true;
        }
      } else if (ch == P020_DATAGRAM_START_CHAR) {
        # ifndef BUILD_NO_DEBUG
        addLog(LOG_LEVEL_DEBUG, F("P1   : Error: Start detected, discarded input."));
        # endif // ifndef BUILD_NO_DEBUG
        _state = ParserState::WAITING; // reset
        return handleP1Char(ch);
      } else {
        addLog(LOG_LEVEL_ERROR, strformat(F("P1   : Receiving unknown: %d,'%c'"), ch, ch));
        invalid = true;
      }
      break;
    case ParserState::CHECKSUM:

      if (validP1char(ch)) {
        addChar(ch);
        ++checkI;

        if (checkI == P020_CHECKSUM_LENGTH) {
          done = true;
        }
      } else {
        invalid = true;
      }
      break;
  } // switch

  if (invalid) {
    // input is not a datagram char
    # ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_DEBUG, F("P1   : Error: DATA corrupt, discarded input."));
    # endif // ifndef BUILD_NO_DEBUG

    # if PLUGIN_020_DEBUG
    serialPrint(F("faulty char>"));
    serialPrint(String(ch));
    serialPrintln("<");
    # endif // if PLUGIN_020_DEBUG
    _state = ParserState::WAITING; // reset
  }

  if (done) {
    done = checkDatagram();

    if (done) {
      // add the cr/lf pair to the datagram ahead of reading both
      // from serial as the datagram has already been validated
      addChar('\r');
      addChar('\n');
    } else if (_CRCcheck) {
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_DEBUG, F("P1   : Error: Invalid CRC, dropped data"));
      # endif // ifndef BUILD_NO_DEBUG
    } else {
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_DEBUG, F("P1   : Error: Invalid datagram, dropped data"));
      # endif // ifndef BUILD_NO_DEBUG
    }
    _state = ParserState::WAITING; // prepare for next one
  }

  return done;
}

#endif // ifdef USES_P020
