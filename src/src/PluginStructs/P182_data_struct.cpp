#include "../PluginStructs/P182_data_struct.h"

#ifdef USES_P182

constexpr uint32_t P182_DATA_HEADER = 0xF4F3F2F1;
constexpr uint32_t P182_ACK_HEADER  = 0xFDFCFBFA;

constexpr uint8_t P182_DATA_TAIL[]  = { 0xF8, 0xF7, 0xF6, 0xF5 };
constexpr uint8_t P182_ACK_TAIL[]   = { 0x04, 0x03, 0x02, 0x01 };
constexpr uint8_t P182_CMD_HEADER[] = { 0xFD, 0xFC, 0xFB, 0xFA };

constexpr uint16_t P182_CMD_ENABLE_CONFIG    = 0x00FF;
constexpr uint16_t P182_CMD_END_CONFIG       = 0x00FE;
constexpr uint16_t P182_CMD_SET_TARGET       = 0x0002;
constexpr uint16_t P182_CMD_READ_TARGET      = 0x0012;
constexpr uint16_t P182_CMD_SET_SENSITIVITY  = 0x0003;
constexpr uint16_t P182_CMD_READ_SENSITIVITY = 0x0013;
constexpr uint16_t P182_CMD_READ_FIRMWARE    = 0x00A0;
constexpr uint16_t P182_CMD_SET_BAUD         = 0x00A1;
constexpr uint16_t P182_CMD_FACTORY_RESET    = 0x00A2;
constexpr uint16_t P182_CMD_RESTART          = 0x00A3;

constexpr uint8_t P182_FACTORY_BAUD_INDEX = 5; // 115200 baud default

uint16_t P182_readLE16(const uint8_t *data)
{
  return static_cast<uint16_t>(data[0]) |
         (static_cast<uint16_t>(data[1]) << 8);
}

uint32_t P182_readLE32(const uint8_t *data)
{
  return static_cast<uint32_t>(data[0]) |
         (static_cast<uint32_t>(data[1]) << 8) |
         (static_cast<uint32_t>(data[2]) << 16) |
         (static_cast<uint32_t>(data[3]) << 24);
}

// Out-of-class definitions retain compatibility with toolchains that use
// pre-C++17 constexpr ODR rules.
constexpr uint8_t  P182_data_struct::P182_MAX_TARGETS;
constexpr uint16_t P182_data_struct::P182_MAX_FRAME_PAYLOAD;
constexpr uint16_t P182_data_struct::P182_MAX_BYTES_PER_CALL;
constexpr uint32_t P182_data_struct::P182_ACK_TIMEOUT_MS;
constexpr uint32_t P182_data_struct::P182_NORMAL_RESUME_TIMEOUT_MS;
constexpr uint8_t  P182_data_struct::P182_CONFIG_RETRIES;
constexpr float    P182_data_struct::P182_MAX_GEOMETRY_FACTOR;

# if P182_ADVANCED_FEATURES
constexpr uint16_t P182_data_struct::P182_DEFAULT_PASS_TIMEOUT_MS;
constexpr uint16_t P182_data_struct::P182_MIN_PASS_TIMEOUT_MS;
constexpr uint16_t P182_data_struct::P182_MAX_PASS_TIMEOUT_MS;
# endif // if P182_ADVANCED_FEATURES

P182_data_struct::P182_data_struct(ESPEasySerialPort portType,
                                   int8_t            rxPin,
                                   int8_t            txPin)
  : _portType(portType),
  _rxPin(rxPin),
  _txPin(txPin)
{}

P182_data_struct::~P182_data_struct()
{
  disconnectSerial();

  if (nullptr != _serial) {
    delete _serial;
    _serial = nullptr;
  }
}

bool P182_data_struct::connectSerial(uint32_t baud)
{
  if (nullptr == _serial) {
    _serial = new (std::nothrow) ESPeasySerial(_portType, _rxPin, _txPin);
  }

  if (nullptr == _serial) {
    addLog(LOG_LEVEL_ERROR, F("P182 : Unable to allocate ESPeasySerial"));
    return false;
  }

  if (_serialRunning) {
    _serial->end();
    _serialRunning = false;
  }

  resetParser();
  _serial->begin(baud);
  _serialRunning = true;
  clearInput();

  return true;
}

void P182_data_struct::disconnectSerial()
{
  if ((nullptr != _serial) && _serialRunning) {
    _serial->end();
  }

  _serialRunning = false;
  _commandBusy   = false;
}

bool P182_data_struct::isRunning() const
{
  return _serialRunning && !_commandBusy;
}

void P182_data_struct::setRuntimeSettings(
  struct EventStruct  *event,
  P182_OperatingMode   operatingMode,
  P182_SpeedUnit       speedUnit,
  P182_TargetSelection targetSelection,
  int8_t               angleMinDeg,
  int8_t               angleMaxDeg,
  bool                 updateDiffOnly,
  bool                 geometryCorrectionEnabled,
  float                perpendicularOffsetM)
{
  const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

  for (uint8_t i = 0; i < valueCount; ++i) {
    _outputOptions[i] = P182_QUERY(i);
  }

  _operatingMode   = operatingMode;
  _speedUnit       = speedUnit;
  _targetSelection = targetSelection;

  _angleMinDeg = constrain(angleMinDeg, -90, 90);
  _angleMaxDeg = constrain(angleMaxDeg, -90, 90);

  if (_angleMinDeg > _angleMaxDeg) {
    std::swap(_angleMinDeg, _angleMaxDeg);
  }

  _updateDiffOnly            = updateDiffOnly;
  _geometryCorrectionEnabled = geometryCorrectionEnabled;
  _perpendicularOffsetM      = constrain(perpendicularOffsetM, 0.0f, 25.0f);

  // Runtime policy changes start with fresh selection/capture state.
  _selectedSnapshot         = Snapshot();
  _capturedSnapshot         = Snapshot();
  _captureEpisodeActive     = false;
  _heldCorrectedSpeedKph    = 0.0f;
  _heldCorrectedApproaching = true;
  _hasHeldCorrectedSpeed    = false;
  _geometryCorrectionValid  = false;
# if P182_ADVANCED_FEATURES
  _vehiclePassActive    = false;
  _vehicleTrackSnapshot = Snapshot();
  _vehicleLastSeenMs    = 0;
  _passSpeedSampleCount = 0;
# endif // if P182_ADVANCED_FEATURES
  _pendingPublish = true;
}

# if P182_ADVANCED_FEATURES

struct P182_VehicleSessionState {
  bool        pending                 = false;
  taskIndex_t taskIndex               = 0;
  uint32_t    vehicleCount            = 0;
  uint32_t    approachCount           = 0;
  uint32_t    recedeCount             = 0;
  float       radarPeakSpeedKph       = 0.0f;
  bool        radarPeakApproaching    = true;
  bool        vehiclePassActive       = false;
  bool        vehiclePassApproaching  = true;
  bool        vehicleTrackValid       = false;
  int8_t      vehicleTrackAngleDeg    = 0;
  uint8_t     vehicleTrackDistanceM   = 0;
  bool        vehicleTrackApproaching = false;
  uint8_t     vehicleTrackSpeedKph    = 0;
  uint8_t     vehicleTrackSnr         = 0;
  uint32_t    vehicleLastSeenMs       = 0;
  float       passTopSpeedsKph[3]     = { 0.0f, 0.0f, 0.0f };
  uint8_t     passSpeedSampleCount    = 0;

};

static P182_VehicleSessionState P182_vehicleSessionState;

void P182_data_struct::setAdvancedSettings(uint16_t passTimeoutMs,
                                           uint8_t  minDistanceM,
                                           uint8_t  maxDistanceM)
{
  _passTimeoutMs = constrain(passTimeoutMs,
                             P182_MIN_PASS_TIMEOUT_MS,
                             P182_MAX_PASS_TIMEOUT_MS);
  _minDistanceM = constrain(minDistanceM, 0u, 100u);
  _maxDistanceM = constrain(maxDistanceM, 0u, 100u);

  if ((_maxDistanceM != 0) && (_minDistanceM > _maxDistanceM)) {
    std::swap(_minDistanceM, _maxDistanceM);
  }

  _vehiclePassActive    = false;
  _vehicleTrackSnapshot = Snapshot();
  _vehicleLastSeenMs    = 0;
  _passSpeedSampleCount = 0;
  _pendingPublish       = true;
}

void P182_data_struct::saveVehicleSessionState(taskIndex_t             taskIndex,
                                               const P182_data_struct *data)
{
  P182_vehicleSessionState.pending =
    (nullptr != data) &&
    data->isRunning() &&
    Settings.TaskDeviceEnabled[taskIndex];
  P182_vehicleSessionState.taskIndex = taskIndex;

  if (!P182_vehicleSessionState.pending) {
    return;
  }

  P182_vehicleSessionState.vehicleCount            = data->_vehicleCount;
  P182_vehicleSessionState.approachCount           = data->_approachCount;
  P182_vehicleSessionState.recedeCount             = data->_recedeCount;
  P182_vehicleSessionState.radarPeakSpeedKph       = data->_radarPeakSpeedKph;
  P182_vehicleSessionState.radarPeakApproaching    = data->_radarPeakApproaching;
  P182_vehicleSessionState.vehiclePassActive       = data->_vehiclePassActive;
  P182_vehicleSessionState.vehiclePassApproaching  = data->_vehiclePassApproaching;
  P182_vehicleSessionState.vehicleTrackValid       = data->_vehicleTrackSnapshot.valid;
  P182_vehicleSessionState.vehicleTrackAngleDeg    = data->_vehicleTrackSnapshot.angleDeg;
  P182_vehicleSessionState.vehicleTrackDistanceM   = data->_vehicleTrackSnapshot.distanceM;
  P182_vehicleSessionState.vehicleTrackApproaching = data->_vehicleTrackSnapshot.approaching;
  P182_vehicleSessionState.vehicleTrackSpeedKph    = data->_vehicleTrackSnapshot.speedKph;
  P182_vehicleSessionState.vehicleTrackSnr         = data->_vehicleTrackSnapshot.snr;
  P182_vehicleSessionState.vehicleLastSeenMs       = data->_vehicleLastSeenMs;
  P182_vehicleSessionState.passSpeedSampleCount    = data->_passSpeedSampleCount;

  for (uint8_t i = 0; i < 3; ++i) {
    P182_vehicleSessionState.passTopSpeedsKph[i] = data->_passTopSpeedsKph[i];
  }
}

void P182_data_struct::restoreVehicleSessionState(taskIndex_t       taskIndex,
                                                  P182_data_struct *data)
{
  if (!P182_vehicleSessionState.pending ||
      (P182_vehicleSessionState.taskIndex != taskIndex)) {
    return;
  }

  P182_vehicleSessionState.pending = false;

  if (nullptr == data) {
    return;
  }

  data->_vehicleCount           = P182_vehicleSessionState.vehicleCount;
  data->_approachCount          = P182_vehicleSessionState.approachCount;
  data->_recedeCount            = P182_vehicleSessionState.recedeCount;
  data->_radarPeakSpeedKph      = P182_vehicleSessionState.radarPeakSpeedKph;
  data->_radarPeakApproaching   = P182_vehicleSessionState.radarPeakApproaching;
  data->_vehiclePassActive      = P182_vehicleSessionState.vehiclePassActive;
  data->_vehiclePassApproaching = P182_vehicleSessionState.vehiclePassApproaching;

  data->_vehicleTrackSnapshot.valid       = P182_vehicleSessionState.vehicleTrackValid;
  data->_vehicleTrackSnapshot.angleDeg    = P182_vehicleSessionState.vehicleTrackAngleDeg;
  data->_vehicleTrackSnapshot.distanceM   = P182_vehicleSessionState.vehicleTrackDistanceM;
  data->_vehicleTrackSnapshot.approaching = P182_vehicleSessionState.vehicleTrackApproaching;
  data->_vehicleTrackSnapshot.speedKph    = P182_vehicleSessionState.vehicleTrackSpeedKph;
  data->_vehicleTrackSnapshot.snr         = P182_vehicleSessionState.vehicleTrackSnr;
  data->_vehicleLastSeenMs                = P182_vehicleSessionState.vehicleLastSeenMs;

  data->_passSpeedSampleCount = P182_vehicleSessionState.passSpeedSampleCount <= 3
    ? P182_vehicleSessionState.passSpeedSampleCount
    : 3;

  for (uint8_t i = 0; i < 3; ++i) {
    data->_passTopSpeedsKph[i] = P182_vehicleSessionState.passTopSpeedsKph[i];
  }

  if (!data->_vehiclePassActive) {
    data->_vehicleTrackSnapshot = Snapshot();
    data->_vehicleLastSeenMs    = 0;
    data->_passSpeedSampleCount = 0;
    data->_passTopSpeedsKph[0]  = 0.0f;
    data->_passTopSpeedsKph[1]  = 0.0f;
    data->_passTopSpeedsKph[2]  = 0.0f;
  }
}

# endif // if P182_ADVANCED_FEATURES

void P182_data_struct::resetParser()
{
  _parserState   = ParserState::FIND_HEADER;
  _frameType     = FrameType::NONE;
  _headerWindow  = 0;
  _payloadLength = 0;
  _payloadIndex  = 0;
  _tailIndex     = 0;
}

void P182_data_struct::consumeByte(uint8_t value)
{
  switch (_parserState)
  {
    case ParserState::FIND_HEADER:
    {
      _headerWindow = (_headerWindow << 8) | value;

      if (_headerWindow == P182_DATA_HEADER) {
        _frameType   = FrameType::DATA;
        _parserState = ParserState::READ_LENGTH_LO;
      } else if (_headerWindow == P182_ACK_HEADER) {
        _frameType   = FrameType::COMMAND_ACK;
        _parserState = ParserState::READ_LENGTH_LO;
      }
      break;
    }

    case ParserState::READ_LENGTH_LO:
      _payloadLength = value;
      _parserState   = ParserState::READ_LENGTH_HI;
      break;

    case ParserState::READ_LENGTH_HI:
      _payloadLength |= value << 8;
      _payloadIndex   = 0;
      _tailIndex      = 0;

      if (_payloadLength > P182_MAX_FRAME_PAYLOAD) {
        ++_oversizeFrames;
        ++_invalidFrames;
        resetParser();
      } else if (_payloadLength == 0) {
        _parserState = ParserState::READ_TAIL;
      } else {
        _parserState = ParserState::READ_PAYLOAD;
      }
      break;

    case ParserState::READ_PAYLOAD:
      _payload[_payloadIndex++] = value;

      if (_payloadIndex >= _payloadLength) {
        _tailIndex   = 0;
        _parserState = ParserState::READ_TAIL;
      }
      break;

    case ParserState::READ_TAIL:
      _tail[_tailIndex++] = value;

      if (_tailIndex >= sizeof(_tail)) {
        const uint8_t *expected =
          (_frameType == FrameType::DATA) ? P182_DATA_TAIL : P182_ACK_TAIL;

        bool validTail = true;

        for (uint8_t i = 0; i < 4; ++i) {
          if (_tail[i] != expected[i]) {
            validTail = false;
            break;
          }
        }

        if (validTail) {
          dispatchFrame();
        } else {
          ++_invalidFrames;
        }

        resetParser();
      }
      break;
  }
}

void P182_data_struct::dispatchFrame()
{
  _lastValidFrameMs = millis();

  if (_frameType == FrameType::DATA) {
    ++_validDataFrames;
    handleDataFrame(_payload, _payloadLength);
  } else if (_frameType == FrameType::COMMAND_ACK) {
    ++_validAckFrames;
    handleAckFrame(_payload, _payloadLength);
  }
}

void P182_data_struct::handleDataFrame(const uint8_t *data, uint16_t length)
{
  _reportedTargetCount = 0;
  _parsedTargetCount   = 0;
  _filteredTargetCount = 0;
  _approachAlarm       = false;

  for (uint8_t i = 0; i < P182_MAX_TARGETS; ++i) {
    _targets[i] = P182_Target();
  }

  // LD2451 sends a zero-length payload when no target is detected.
  if (length == 0) {
    updateSnapshots();
    _pendingPublish = true;
    return;
  }

  if (length < 2) {
    ++_invalidFrames;
    return;
  }

  _reportedTargetCount = data[0];
  _approachAlarm       = data[1] != 0;

  const uint8_t targetsAvailable = (length - 2) / 5;
  const uint8_t targetsToParse   = min(min(_reportedTargetCount, targetsAvailable), P182_MAX_TARGETS);

  if (2 + (_reportedTargetCount * 5) > length) {
    ++_invalidFrames;
  }

  for (uint8_t i = 0; i < targetsToParse; ++i) {
    const uint16_t offset = 2 + (i * 5);
    P182_Target  & target = _targets[i];

    target.angleDeg     = static_cast<int16_t>(data[offset]) - 0x80;
    target.distanceM    = data[offset + 1];
    target.directionRaw = data[offset + 2];
    target.speedKph     = data[offset + 3];
    target.snr          = data[offset + 4];

    // Direction values outside 0/1 are not defined by the current protocol.
    target.valid = target.directionRaw <= 1;

    if (target.valid) {
      // LD2451 direction byte: 1 = approaching, 0 = moving away.
      target.approaching = target.directionRaw == 1;
      ++_parsedTargetCount;
    }
  }

  updateSnapshots();
  _pendingPublish = true;
}

void P182_data_struct::handleAckFrame(const uint8_t *data, uint16_t length)
{
  if (length < 4) {
    ++_invalidFrames;
    return;
  }

  _lastAckCommand    = P182_readLE16(data);
  _lastAckStatus     = P182_readLE16(data + 2);
  _lastAckDataLength = min(static_cast<uint8_t>(length - 4),
                           static_cast<uint8_t>(sizeof(_lastAckData)));

  if (_lastAckDataLength > 0) {
    memcpy(_lastAckData, data + 4, _lastAckDataLength);
  }

  ++_ackSequence;
}

uint16_t P182_data_struct::drainSerial()
{
  if ((nullptr == _serial) || !_serialRunning) {
    return 0;
  }

  uint16_t count = 0;
  int avail      = _serial->available();

  while ((avail > 0) && (count < P182_MAX_BYTES_PER_CALL)) {
    const int value = _serial->read();

    if (value >= 0) {
      consumeByte(value & 0xFF);
      ++count;
    }

    avail--;

    if (!avail) { avail = _serial->available(); }
  }

  return count;
}

void P182_data_struct::clearInput()
{
  if (nullptr == _serial) {
    return;
  }

  while (_serial->available() > 0) {
    _serial->read();
  }

  resetParser();
}

bool P182_data_struct::sendCommand(uint16_t       command,
                                   const uint8_t *params,
                                   uint8_t        paramLength)
{
  if ((nullptr == _serial) || !_serialRunning) {
    return false;
  }

  const uint16_t framePayloadLength = 2 + paramLength;
  const uint8_t  lengthBytes[2]     = {
    static_cast<uint8_t>(framePayloadLength & 0xFF),
    static_cast<uint8_t>((framePayloadLength >> 8) & 0xFF)
  };
  const uint8_t  commandBytes[2] = {
    static_cast<uint8_t>(command & 0xFF),
    static_cast<uint8_t>((command >> 8) & 0xFF)
  };

  _serial->write(P182_CMD_HEADER, sizeof(P182_CMD_HEADER));
  _serial->write(lengthBytes,     sizeof(lengthBytes));
  _serial->write(commandBytes,    sizeof(commandBytes));

  if ((nullptr != params) && (paramLength > 0)) {
    _serial->write(params, paramLength);
  }

  _serial->write(P182_ACK_TAIL, sizeof(P182_ACK_TAIL));
  return true;
}

bool P182_data_struct::sendCommandAndWait(uint16_t       command,
                                          const uint8_t *params,
                                          uint8_t        paramLength,
                                          uint8_t       *replyData,
                                          uint8_t       *replyLength,
                                          uint8_t        replyCapacity,
                                          uint32_t       timeoutMs)
{
  const uint32_t startingSequence = _ackSequence;
  const uint16_t expectedAck      = command | 0x0100;

  if (!sendCommand(command, params, paramLength)) {
    return false;
  }

  const uint32_t start = millis();

  while (timePassedSince(start) < static_cast<int32_t>(timeoutMs)) {
    drainSerial();

    if (_ackSequence != startingSequence) {
      if ((_lastAckCommand == expectedAck) && (_lastAckStatus == 0)) {
        if (nullptr != replyLength) {
          *replyLength = min(_lastAckDataLength, replyCapacity);
        }

        if ((nullptr != replyData) && (replyCapacity > 0)) {
          const uint8_t copyLength = min(_lastAckDataLength, replyCapacity);
          memcpy(replyData, _lastAckData, copyLength);
        }

        return true;
      }

      // Another ACK may have been received. Keep waiting for the expected one.
    }

    delay(1);
  }

  ++_commandTimeouts;
  return false;
}

bool P182_data_struct::enterConfigMode()
{
  const uint8_t enableValue[2] = { 0x01, 0x00 };

  return sendCommandAndWait(P182_CMD_ENABLE_CONFIG,
                            enableValue,
                            sizeof(enableValue));
}

bool P182_data_struct::exitConfigMode()
{
  return sendCommandAndWait(P182_CMD_END_CONFIG,
                            nullptr,
                            0);
}

bool P182_data_struct::restartRadar()
{
  return sendCommandAndWait(P182_CMD_RESTART,
                            nullptr,
                            0,
                            nullptr,
                            nullptr,
                            0,
                            300);
}

bool P182_data_struct::setSerialBaud(uint32_t baud)
{
  if (nullptr == _serial) {
    return connectSerial(baud);
  }

  if (_serialRunning) {
    _serial->end();
  }

  _serialRunning = false;
  resetParser();
  _serial->begin(baud);
  _serialRunning = true;
  delay(30);
  clearInput();

  return true;
}

uint32_t P182_data_struct::baudFromIndex(uint16_t index)
{
  switch (index)
  {
    case 1: return 9600UL;
    case 2: return 19200UL;
    case 3: return 38400UL;
    case 4: return 57600UL;
    case 5: return 115200UL;
    case 6: return 230400UL;
    case 7: return 256000UL;
    case 8: return 460800UL;
  }
  return 0;
}

bool P182_data_struct::beginConfigTransaction()
{
  if ((nullptr == _serial) || !_serialRunning || _commandBusy) {
    return false;
  }

  _commandBusy = true;
  drainSerial();
  clearInput();

  if (enterConfigMode()) {
    return true;
  }

  // The command may have reached the radar even when its ACK was missed.
  // Always restore normal reporting before the caller retries.
  endConfigTransaction();
  return false;
}

bool P182_data_struct::waitForNormalData(uint32_t startFrameCount, uint32_t timeoutMs)
{
  const uint32_t start = millis();

  while (timePassedSince(start) < static_cast<int32_t>(timeoutMs)) {
    drainSerial();

    if (_validDataFrames != startFrameCount) {
      return true;
    }

    delay(1);
  }

  return false;
}

bool P182_data_struct::endConfigTransaction()
{
  const uint32_t startFrameCount = _validDataFrames;
  bool resumed                   = false;

  for (uint8_t attempt = 0; attempt < P182_CONFIG_RETRIES; ++attempt) {
    exitConfigMode();

    if (waitForNormalData(startFrameCount, P182_NORMAL_RESUME_TIMEOUT_MS)) {
      resumed = true;
      break;
    }

    if (attempt + 1 < P182_CONFIG_RETRIES) {
      ++_configRetries;
    }
  }

  if (!resumed) {
    ++_normalResumeFailures;

    // A restart is the final recovery path if the radar remained in
    // configuration mode after repeated End Configuration commands.
    if (restartRadar()) {
      delay(300); // Allow the radar to restart before checking for normal frames.
      resumed = waitForNormalData(_validDataFrames, P182_NORMAL_RESUME_TIMEOUT_MS);
    }
  }

  _commandBusy = false;
  return resumed;
}

void P182_data_struct::invalidateRadarConfiguration()
{
  _radarConfig.valid = false;
  _firmwareValid     = false;
}

bool P182_data_struct::readFirmware(String& version)
{
  uint8_t reply[16]   = {};
  uint8_t replyLength = 0;

  if (!sendCommandAndWait(P182_CMD_READ_FIRMWARE,
                          nullptr,
                          0,
                          reply,
                          &replyLength,
                          sizeof(reply)) ||
      (replyLength < 8)) {
    return false;
  }

  const uint16_t firmwareType = P182_readLE16(reply);

  if (firmwareType != 0x2451) {
    return false;
  }

  const uint16_t majorRaw = P182_readLE16(reply + 2);
  const uint32_t minorRaw = P182_readLE32(reply + 4);
  version = strformat(F("V%u.%02u.%08lX"), (majorRaw >> 8) & 0xFF, majorRaw & 0xFF, minorRaw);
  return true;
}

bool P182_data_struct::readTargetConfiguration(P182_RadarConfig& config)
{
  uint8_t reply[16]   = {};
  uint8_t replyLength = 0;

  if (!sendCommandAndWait(P182_CMD_READ_TARGET,
                          nullptr,
                          0,
                          reply,
                          &replyLength,
                          sizeof(reply)) ||
      (replyLength < 4)) {
    return false;
  }

  config.maxDistanceM   = reply[0];
  config.direction      = reply[1];
  config.minSpeedKph    = reply[2];
  config.noTargetDelayS = reply[3];

  return (config.maxDistanceM >= 10) &&
         (config.maxDistanceM <= 100) &&
         (config.direction <= 2) &&
         (config.minSpeedKph <= 120);
}

bool P182_data_struct::readSensitivityConfiguration(P182_RadarConfig& config)
{
  uint8_t reply[16]   = {};
  uint8_t replyLength = 0;

  if (!sendCommandAndWait(P182_CMD_READ_SENSITIVITY,
                          nullptr,
                          0,
                          reply,
                          &replyLength,
                          sizeof(reply)) ||
      (replyLength < 4)) {
    return false;
  }

  config.triggerCount = reply[0];
  config.sensitivity  = reply[1];

  return (config.triggerCount >= 1) &&
         (config.triggerCount <= 10) &&
         ((config.sensitivity == 0) ||
          ((config.sensitivity >= 3) && (config.sensitivity <= 8)));
}

bool P182_data_struct::refreshRadarConfiguration()
{
  invalidateRadarConfiguration();

  if ((nullptr == _serial) || !_serialRunning) {
    return false;
  }

  for (uint8_t attempt = 0; attempt < P182_CONFIG_RETRIES; ++attempt) {
    ++_configAttempts;
    P182_RadarConfig config;
    String version;

    if (beginConfigTransaction()) {
      const bool firmwareOk    = readFirmware(version);
      const bool targetOk      = readTargetConfiguration(config);
      const bool sensitivityOk = readSensitivityConfiguration(config);
      const bool resumed       = endConfigTransaction();

      if (firmwareOk) {
        _firmwareVersion = version;
        _firmwareValid   = true;
      }

      if (firmwareOk && targetOk && sensitivityOk && resumed) {
        config.valid = true;
        _radarConfig = config;
        ++_configSuccesses;
        return true;
      }
    }

    if (attempt + 1 < P182_CONFIG_RETRIES) {
      ++_configRetries;
      delay(10);
    }
  }

  _radarConfig.valid = false;

  if (!_firmwareValid) {
    _firmwareVersion = F("Unknown");
  }
  return false;
}

bool P182_data_struct::writeRadarConfiguration(uint8_t maxDistanceM,
                                               uint8_t direction,
                                               uint8_t minSpeedKph,
                                               uint8_t noTargetDelayS,
                                               uint8_t triggerCount,
                                               uint8_t sensitivity)
{
  if (!_radarConfig.valid ||
      (maxDistanceM < 10) || (maxDistanceM > 100) ||
      (direction > 2) ||
      (minSpeedKph > 120) ||
      (triggerCount < 1) || (triggerCount > 10) ||
      !((sensitivity == 0) || ((sensitivity >= 3) && (sensitivity <= 8)))) {
    return false;
  }

  const bool targetChanged =
    (_radarConfig.maxDistanceM != maxDistanceM) ||
    (_radarConfig.direction != direction) ||
    (_radarConfig.minSpeedKph != minSpeedKph) ||
    (_radarConfig.noTargetDelayS != noTargetDelayS);

  const bool sensitivityChanged =
    (_radarConfig.triggerCount != triggerCount) ||
    (_radarConfig.sensitivity != sensitivity);

  if (!targetChanged && !sensitivityChanged) {
    return true;
  }

  for (uint8_t attempt = 0; attempt < P182_CONFIG_RETRIES; ++attempt) {
    ++_configAttempts;

    if (beginConfigTransaction()) {
      bool writeOk = true;

      if (targetChanged) {
        const uint8_t targetParams[4] = {
          maxDistanceM,
          direction,
          minSpeedKph,
          noTargetDelayS
        };
        writeOk = sendCommandAndWait(P182_CMD_SET_TARGET,
                                     targetParams,
                                     sizeof(targetParams));
      }

      if (writeOk && sensitivityChanged) {
        const uint8_t sensitivityParams[4] = {
          triggerCount,
          sensitivity,
          0,
          0
        };
        writeOk = sendCommandAndWait(P182_CMD_SET_SENSITIVITY,
                                     sensitivityParams,
                                     sizeof(sensitivityParams));
      }

      P182_RadarConfig verified;
      const bool targetOk      = writeOk && readTargetConfiguration(verified);
      const bool sensitivityOk = writeOk && readSensitivityConfiguration(verified);
      const bool resumed       = endConfigTransaction();

      const bool valuesMatch =
        targetOk && sensitivityOk &&
        (verified.maxDistanceM == maxDistanceM) &&
        (verified.direction == direction) &&
        (verified.minSpeedKph == minSpeedKph) &&
        (verified.noTargetDelayS == noTargetDelayS) &&
        (verified.triggerCount == triggerCount) &&
        (verified.sensitivity == sensitivity);

      if (writeOk && valuesMatch && resumed) {
        verified.valid = true;
        _radarConfig   = verified;
        ++_configSuccesses;
        return true;
      }
    }

    if (attempt + 1 < P182_CONFIG_RETRIES) {
      ++_configRetries;
      delay(10);
    }
  }

  _radarConfig.valid = false;
  return false;
}

bool P182_data_struct::factoryReset()
{
  if ((nullptr == _serial) || !_serialRunning) {
    return false;
  }

  _commandBusy = true;
  drainSerial();
  clearInput();
  bool success = false;

  if (enterConfigMode()) {
    const bool resetAck   = sendCommandAndWait(P182_CMD_FACTORY_RESET, nullptr, 0);
    const bool restartAck = resetAck && restartRadar();
    success = resetAck && restartAck;
  }

  invalidateRadarConfiguration();
  _firmwareVersion = F("Unknown");

  delay(500); // Allow factory reset and restart to complete before reconnecting.
  setSerialBaud(P182_NORMAL_BAUD);
  _commandBusy = false;

  return success && refreshRadarConfiguration();
}

bool P182_data_struct::recoverFactoryBaud()
{
  if (nullptr == _serial) {
    if (!connectSerial(P182_NORMAL_BAUD)) {
      return false;
    }
  }

  _commandBusy = true;
  const uint16_t baudIndices[8] = { 5, 1, 2, 3, 4, 6, 7, 8 };
  bool found                    = false;
  bool changed                  = false;
  uint32_t foundBaud            = 0;

  for (uint8_t i = 0; i < 8; ++i) {
    const uint32_t baud = baudFromIndex(baudIndices[i]);

    if (baud == 0) {
      continue;
    }

    setSerialBaud(baud);
    drainSerial();
    clearInput();

    if (enterConfigMode()) {
      found     = true;
      foundBaud = baud;
      const uint8_t factoryBaudParam[2] = { P182_FACTORY_BAUD_INDEX, 0x00 };
      const bool    baudAck             = sendCommandAndWait(P182_CMD_SET_BAUD,
                                                             factoryBaudParam,
                                                             sizeof(factoryBaudParam));
      const bool restartAck = baudAck && restartRadar();
      changed = baudAck && restartAck;
      break;
    }
  }

  if (found) {
    addLog(LOG_LEVEL_INFO, concat(F("P182 : recoverbaud found LD2451 at "), foundBaud));
  } else {
    addLog(LOG_LEVEL_ERROR, F("P182 : recoverbaud could not find an LD2451 at any documented baud"));
  }

  delay(changed ? 500 : 50); // Allow restart or serial settling before restoring normal baud.
  setSerialBaud(P182_NORMAL_BAUD);
  _commandBusy = false;

  return changed && refreshRadarConfiguration();
}

bool P182_data_struct::targetPassesFilter(const P182_Target& target) const
{
  if (!target.valid) {
    return false;
  }

  if ((target.angleDeg < _angleMinDeg) ||
      (target.angleDeg > _angleMaxDeg)) {
    return false;
  }

# if P182_ADVANCED_FEATURES

  if ((_minDistanceM > 0) && (target.distanceM < _minDistanceM)) {
    return false;
  }

  if ((_maxDistanceM > 0) && (target.distanceM > _maxDistanceM)) {
    return false;
  }
# endif // if P182_ADVANCED_FEATURES

  return true;
}

bool P182_data_struct::chooseTarget(P182_Target& target) const
{
  bool found = false;
  P182_Target best;

  for (uint8_t i = 0; i < min(_reportedTargetCount, P182_MAX_TARGETS); ++i) {
    const P182_Target& candidate = _targets[i];

    if (!targetPassesFilter(candidate)) {
      continue;
    }

    if ((_targetSelection == P182_TargetSelection::FASTEST_APPROACHING) &&
        !candidate.approaching) {
      continue;
    }

    if ((_targetSelection == P182_TargetSelection::FASTEST_RECEDING) &&
        candidate.approaching) {
      continue;
    }

    if (!found) {
      best  = candidate;
      found = true;

      if (_targetSelection == P182_TargetSelection::FIRST_REPORTED) {
        break;
      }
      continue;
    }

    switch (_targetSelection)
    {
      case P182_TargetSelection::NEAREST:

        if (candidate.distanceM < best.distanceM) {
          best = candidate;
        }
        break;

      case P182_TargetSelection::FASTEST:
      case P182_TargetSelection::FASTEST_APPROACHING:
      case P182_TargetSelection::FASTEST_RECEDING:

        if (candidate.speedKph > best.speedKph) {
          best = candidate;
        }
        break;

      case P182_TargetSelection::HIGHEST_SNR:

        if (candidate.snr > best.snr) {
          best = candidate;
        }
        break;

      case P182_TargetSelection::FIRST_REPORTED:
        break;
    }
  }

  if (found) {
    target = best;
  }

  return found;
}

P182_data_struct::Snapshot P182_data_struct::makeSnapshot(const P182_Target& target)
{
  Snapshot snapshot;

  snapshot.valid       = target.valid;
  snapshot.angleDeg    = target.angleDeg;
  snapshot.distanceM   = target.distanceM;
  snapshot.approaching = target.approaching;
  snapshot.speedKph    = target.speedKph;
  snapshot.snr         = target.snr;
  return snapshot;
}

void P182_data_struct::clearContinuousSnapshot()
{
  _selectedSnapshot         = Snapshot();
  _heldCorrectedSpeedKph    = 0.0f;
  _heldCorrectedApproaching = true;
  _hasHeldCorrectedSpeed    = false;
  _geometryCorrectionValid  = false;
}

bool P182_data_struct::calculateCorrectedSpeedKph(const Snapshot& snapshot,
                                                  float         & correctedSpeedKph) const
{
  correctedSpeedKph = 0.0f;

  if (!snapshot.valid || !_geometryCorrectionEnabled || (_perpendicularOffsetM <= 0.0f)) {
    return false;
  }

  const float rangeM = snapshot.distanceM;

  if (rangeM <= _perpendicularOffsetM) {
    return false;
  }

  const float denominatorSquared =
    (rangeM * rangeM) - (_perpendicularOffsetM * _perpendicularOffsetM);

  if (denominatorSquared <= 0.0f) {
    return false;
  }

  const float factor = rangeM / sqrtf(denominatorSquared);

  if (!std::isfinite(factor) || (factor > P182_MAX_GEOMETRY_FACTOR)) {
    return false;
  }

  correctedSpeedKph = snapshot.speedKph * factor;
  return true;
}

void P182_data_struct::updateGeometryCorrectionState(const Snapshot& snapshot)
{
  _geometryCorrectionValid = false;

  if (!_geometryCorrectionEnabled) {
    _hasHeldCorrectedSpeed = false;
    return;
  }

  if (!snapshot.valid) {
    _heldCorrectedSpeedKph    = 0.0f;
    _heldCorrectedApproaching = true;
    _hasHeldCorrectedSpeed    = false;
    return;
  }

  float corrected = 0.0f;

  if (calculateCorrectedSpeedKph(snapshot, corrected)) {
    _heldCorrectedSpeedKph    = corrected;
    _heldCorrectedApproaching = snapshot.approaching;
    _hasHeldCorrectedSpeed    = true;
    _geometryCorrectionValid  = true;
  }
}

# if P182_ADVANCED_FEATURES

bool P182_data_struct::vehicleTargetMatches(const Snapshot& candidate, uint32_t nowMs) const
{
  if (!_vehiclePassActive || !candidate.valid || !_vehicleTrackSnapshot.valid) {
    return false;
  }

  const uint32_t elapsedMs = min(nowMs - _vehicleLastSeenMs,
                                 static_cast<uint32_t>(_passTimeoutMs));
  const uint32_t distanceLimit = 4U + ((elapsedMs * 40U) / 1000U);
  const uint32_t angleLimit    = 20U + ((elapsedMs * 40U) / 1000U);
  const uint32_t speedLimit    = 15U + ((elapsedMs * 20U) / 1000U);

  const uint32_t distanceDelta = abs(candidate.distanceM - _vehicleTrackSnapshot.distanceM);
  const uint32_t angleDelta    = abs(candidate.angleDeg - _vehicleTrackSnapshot.angleDeg);
  const uint32_t speedDelta    = abs(candidate.speedKph - _vehicleTrackSnapshot.speedKph);

  // A direction change close to the perpendicular crossing can still belong
  // to the same physical vehicle. At longer range, a direction change is
  // treated as a different target.
  const bool directionCompatible =
    (candidate.approaching == _vehicleTrackSnapshot.approaching) ||
    (candidate.distanceM <= 25) ||
    (_vehicleTrackSnapshot.distanceM <= 25);

  return directionCompatible &&
         (distanceDelta <= distanceLimit) &&
         (angleDelta <= angleLimit) &&
         (speedDelta <= speedLimit);
}

void P182_data_struct::addVehiclePassSpeedSample(const Snapshot& candidate)
{
  if (!candidate.valid) {
    return;
  }

  float sampleKph = candidate.speedKph;

  if (_geometryCorrectionEnabled &&
      !calculateCorrectedSpeedKph(candidate, sampleKph)) {
    return;
  }

  if (_passSpeedSampleCount < 3) {
    _passTopSpeedsKph[_passSpeedSampleCount++] = sampleKph;
  } else if (sampleKph > _passTopSpeedsKph[0]) {
    _passTopSpeedsKph[0] = sampleKph;
  } else {
    return;
  }


  // Keep the retained samples sorted low-to-high. With 3 samples the middle
  // value is the median of the three highest valid samples seen in the pass.
  const size_t size = _passSpeedSampleCount;
  std::sort(_passTopSpeedsKph, _passTopSpeedsKph + size);
}

void P182_data_struct::startVehiclePass(const Snapshot& candidate, uint32_t nowMs)
{
  _vehiclePassActive      = true;
  _vehiclePassApproaching = candidate.approaching;
  ++_vehicleCount;

  if (_vehiclePassApproaching) {
    ++_approachCount;
  } else {
    ++_recedeCount;
  }

  _vehicleTrackSnapshot = candidate;
  _vehicleLastSeenMs    = nowMs;
  _passSpeedSampleCount = 0;
  _passTopSpeedsKph[0]  = 0.0f;
  _passTopSpeedsKph[1]  = 0.0f;
  _passTopSpeedsKph[2]  = 0.0f;
  addVehiclePassSpeedSample(candidate);
  _pendingPublish = true;
}

float P182_data_struct::vehiclePassSpeedEstimateKph() const
{
  if (_passSpeedSampleCount == 0) {
    return 0.0f;
  }

  if (_passSpeedSampleCount == 1) {
    return _passTopSpeedsKph[0];
  }

  if (_passSpeedSampleCount == 2) {
    return (_passTopSpeedsKph[0] + _passTopSpeedsKph[1]) * 0.5f;
  }

  return _passTopSpeedsKph[1];
}

float P182_data_struct::displayedVehiclePassSpeedKph() const
{
  return _vehiclePassActive ? vehiclePassSpeedEstimateKph() : _radarPeakSpeedKph;
}

bool P182_data_struct::displayedVehiclePassApproaching() const
{
  return _vehiclePassActive ? _vehiclePassApproaching : _radarPeakApproaching;
}

void P182_data_struct::completeVehiclePass()
{
  if (!_vehiclePassActive) {
    return;
  }

  _radarPeakSpeedKph    = vehiclePassSpeedEstimateKph();
  _radarPeakApproaching = _vehiclePassApproaching;

  _vehiclePassActive    = false;
  _vehicleTrackSnapshot = Snapshot();
  _vehicleLastSeenMs    = 0;
  _passSpeedSampleCount = 0;
  _pendingPublish       = true;
}

bool P182_data_struct::checkVehiclePassTimeout()
{
  if (!_vehiclePassActive || (_vehicleLastSeenMs == 0)) {
    return false;
  }

  if ((millis() - _vehicleLastSeenMs) < _passTimeoutMs) {
    return false;
  }

  completeVehiclePass();

  // A pass can also expire when the radar stops delivering target frames.
  // In Continuous mode, clear current-target data so only completed-pass
  // statistics remain retained after the target is gone.
  if (_operatingMode == P182_OperatingMode::CONTINUOUS) {
    clearContinuousSnapshot();
  }

  return true;
}

void P182_data_struct::updateVehiclePass(const Snapshot& candidate, bool hasSelectedTarget)
{
  const uint32_t nowMs = millis();

  if (!hasSelectedTarget || !candidate.valid) {
    checkVehiclePassTimeout();
    return;
  }

  if (!_vehiclePassActive) {
    startVehiclePass(candidate, nowMs);
    return;
  }

  // With one filtered target there is no competing target identity to resolve.
  // Keep the pass continuous while that target remains present, even if the
  // radar shifts its dominant reflection point across the same vehicle.
  if ((_filteredTargetCount == 1) || vehicleTargetMatches(candidate, nowMs)) {
    _vehicleTrackSnapshot = candidate;
    _vehicleLastSeenMs    = nowMs;
    addVehiclePassSpeedSample(candidate);
    return;
  }

  // Multiple-target frames still use continuity matching. If no candidate
  // matches before the configured timeout, close the old pass and start a new
  // pass from the currently selected target.
  if ((nowMs - _vehicleLastSeenMs) >= _passTimeoutMs) {
    completeVehiclePass();
    startVehiclePass(candidate, nowMs);
  }
}

void P182_data_struct::resetVehicleCounts()
{
  _vehicleCount   = 0;
  _approachCount  = 0;
  _recedeCount    = 0;
  _pendingPublish = true;
}

# endif // if P182_ADVANCED_FEATURES

void P182_data_struct::updateSnapshots()
{
  _filteredTargetCount = 0;

  for (uint8_t i = 0; i < min(_reportedTargetCount, P182_MAX_TARGETS); ++i) {
    if (targetPassesFilter(_targets[i])) {
      ++_filteredTargetCount;
    }
  }

  P182_Target selected;
  const bool  hasSelectedTarget = chooseTarget(selected);

# if P182_ADVANCED_FEATURES
  const Snapshot passCandidate = hasSelectedTarget ? makeSnapshot(selected) : Snapshot();
  updateVehiclePass(passCandidate, hasSelectedTarget);
# endif // if P182_ADVANCED_FEATURES

  if (_operatingMode == P182_OperatingMode::CONTINUOUS) {
    if (hasSelectedTarget) {
      _selectedSnapshot = makeSnapshot(selected);
      updateGeometryCorrectionState(_selectedSnapshot);
    } else {
      clearContinuousSnapshot();
    }
    return;
  }

  // Captured mode retains the highest valid speed observed during one
  // detection episode. With geometry correction enabled, samples outside the
  // valid correction range do not replace the captured value.
  if (hasSelectedTarget) {
    const Snapshot candidate = makeSnapshot(selected);
    _geometryCorrectionValid = false;

    if (!_captureEpisodeActive) {
      _captureEpisodeActive = true;
      _capturedSnapshot     = Snapshot();
    }

    if (_geometryCorrectionEnabled) {
      float candidateCorrected = 0.0f;

      if (calculateCorrectedSpeedKph(candidate, candidateCorrected)) {
        _geometryCorrectionValid = true;

        float capturedCorrected = 0.0f;

        if (!_capturedSnapshot.valid ||
            !calculateCorrectedSpeedKph(_capturedSnapshot, capturedCorrected) ||
            (candidateCorrected > capturedCorrected)) {
          _capturedSnapshot = candidate;
        }
      }
    } else if (!_capturedSnapshot.valid ||
               (candidate.speedKph > _capturedSnapshot.speedKph)) {
      _capturedSnapshot = candidate;
    }
  } else if (_captureEpisodeActive) {
    _captureEpisodeActive    = false;
    _geometryCorrectionValid = false;
  }
}

const P182_data_struct::Snapshot& P182_data_struct::activeSnapshot() const
{
  return (_operatingMode == P182_OperatingMode::CAPTURED)
    ? _capturedSnapshot
    : _selectedSnapshot;
}

float P182_data_struct::rawSpeedKph(const Snapshot& snapshot) const
{
  return snapshot.valid ? snapshot.speedKph : 0.0f;
}

float P182_data_struct::outputSpeedKph(const Snapshot& snapshot) const
{
  if (!snapshot.valid) {
    return 0.0f;
  }

  if (!_geometryCorrectionEnabled) {
    return snapshot.speedKph;
  }

  if (_operatingMode == P182_OperatingMode::CAPTURED) {
    float corrected = 0.0f;
    return calculateCorrectedSpeedKph(snapshot, corrected) ? corrected : 0.0f;
  }

  return _hasHeldCorrectedSpeed ? _heldCorrectedSpeedKph : 0.0f;
}

bool P182_data_struct::outputApproaching(const Snapshot& snapshot) const
{
  if (!_geometryCorrectionEnabled || (_operatingMode == P182_OperatingMode::CAPTURED)) {
    return snapshot.approaching;
  }

  return _hasHeldCorrectedSpeed ? _heldCorrectedApproaching : snapshot.approaching;
}

float P182_data_struct::speedToSelectedUnit(float speedKph) const
{
  return (_speedUnit == P182_SpeedUnit::MPH)
    ? speedKph * P182_KPH_TO_MPH
    : speedKph;
}

float P182_data_struct::getOutputValue(uint8_t outputOption) const
{
  const Snapshot& snapshot = activeSnapshot();

  switch (static_cast<P182_OutputValue>(outputOption))
  {
    case P182_OutputValue::P182_OUTPUT_SPEED:
      return speedToSelectedUnit(outputSpeedKph(snapshot));

    case P182_OutputValue::P182_OUTPUT_SIGNED_SPEED:

      if (!snapshot.valid) {
        return 0.0f;
      }
      return speedToSelectedUnit(outputSpeedKph(snapshot)) *
             (outputApproaching(snapshot) ? 1.0f : -1.0f);

    case P182_OutputValue::P182_OUTPUT_DISTANCE:
      return snapshot.valid ? snapshot.distanceM : 0.0f;

    case P182_OutputValue::P182_OUTPUT_ANGLE:
      return snapshot.valid ? snapshot.angleDeg : 0.0f;

    case P182_OutputValue::P182_OUTPUT_SNR:
      return snapshot.valid ? snapshot.snr : 0.0f;

    case P182_OutputValue::P182_OUTPUT_TARGET_COUNT:
      return _reportedTargetCount;

    case P182_OutputValue::P182_OUTPUT_APPROACH_ALARM:
      return _approachAlarm ? 1.0f : 0.0f;

    case P182_OutputValue::P182_OUTPUT_RAW_SPEED:
      return speedToSelectedUnit(rawSpeedKph(snapshot));

    case P182_OutputValue::P182_OUTPUT_RAW_SIGNED_SPEED:

      if (!snapshot.valid) {
        return 0.0f;
      }
      return speedToSelectedUnit(rawSpeedKph(snapshot)) *
             (snapshot.approaching ? 1.0f : -1.0f);

    case P182_OutputValue::P182_OUTPUT_FILTERED_TARGET_COUNT:
      return _filteredTargetCount;

    case P182_OutputValue::P182_OUTPUT_GEOMETRY_CORRECTION_VALID:
      return _geometryCorrectionValid ? 1.0f : 0.0f;

# if P182_ADVANCED_FEATURES
    case P182_OutputValue::P182_OUTPUT_PEAK_SPEED:
      return speedToSelectedUnit(displayedVehiclePassSpeedKph());

    case P182_OutputValue::P182_OUTPUT_PEAK_SIGNED_SPEED:
    {
      const float passSpeedKph = displayedVehiclePassSpeedKph();

      if (passSpeedKph <= 0.0f) {
        return 0.0f;
      }
      return speedToSelectedUnit(passSpeedKph) *
             (displayedVehiclePassApproaching() ? 1.0f : -1.0f);
    }

    case P182_OutputValue::P182_OUTPUT_VEHICLE_COUNT:
      return static_cast<float>(_vehicleCount);

    case P182_OutputValue::P182_OUTPUT_APPROACH_COUNT:
      return static_cast<float>(_approachCount);

    case P182_OutputValue::P182_OUTPUT_RECEDE_COUNT:
      return static_cast<float>(_recedeCount);

    case P182_OutputValue::P182_OUTPUT_VEHICLE_PASS_ACTIVE:
      return _vehiclePassActive ? 1.0f : 0.0f;
# endif // if P182_ADVANCED_FEATURES
  }

  return 0.0f;
}

void P182_data_struct::copyOutputsToUserVar(struct EventStruct *event) const
{
  if (nullptr == event) {
    return;
  }

  const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

  for (uint8_t i = 0; i < valueCount; ++i) {
    UserVar.setFloat(event->TaskIndex,
                     i,
                     getOutputValue(P182_QUERY(i)));
  }
}

bool P182_data_struct::outputsChanged(struct EventStruct *event) const
{
  const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

  for (uint8_t i = 0; i < valueCount; ++i) {
    const float value = getOutputValue(P182_QUERY(i));

    if (isnan(_lastPublished[i]) || (value != _lastPublished[i])) {
      return true;
    }
  }

  return false;
}

void P182_data_struct::storePublishedOutputs(struct EventStruct *event)
{
  const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

  for (uint8_t i = 0; i < valueCount; ++i) {
    _lastPublished[i] = getOutputValue(P182_QUERY(i));
  }
}

void P182_data_struct::maybePublish(struct EventStruct *event)
{
  if ((nullptr == event) || !_pendingPublish) {
    return;
  }

  copyOutputsToUserVar(event);

  if (timePassedSince(_lastPublishMs) < static_cast<int32_t>(P182_MIN_PUBLISH_MS)) {
    return;
  }

  const bool changed = outputsChanged(event);

  if (!_updateDiffOnly || changed) {
    sendData(event);
    storePublishedOutputs(event);
    _lastPublishMs = millis();
  }

  _pendingPublish = false;
}

bool P182_data_struct::processSensor(struct EventStruct *event)
{
  if (!_serialRunning) {
    return false;
  }

  drainSerial();

# if P182_ADVANCED_FEATURES
  checkVehiclePassTimeout();
# endif

  if (!_commandBusy) {
    maybePublish(event);
  }

  return true;
}

bool P182_data_struct::plugin_read(struct EventStruct *event)
{
  if (!_serialRunning) {
    return false;
  }

  // P182 is an asynchronous streaming sensor. Keep UserVar current when a
  // read is requested, but do not let the ESPEasy task timer create a second
  // publication path. maybePublish() is the sole event publisher.
  copyOutputsToUserVar(event);
  return false;
}

bool P182_data_struct::plugin_write(struct EventStruct *event, const String& string)
{
  const String command    = parseString(string, 1);
  const String subCommand = parseString(string, 2);

  if (!equals(command, F("ld2451"))) {
    return false;
  }

  if (equals(subCommand, F("logall"))) {
    logAll();
    return true;
  } else
  if (equals(subCommand, F("recoverbaud"))) {
    const bool success = recoverFactoryBaud();
    addLog(success ? LOG_LEVEL_INFO : LOG_LEVEL_ERROR,
           concat(F("P182 : recoverbaud "), success ? F("completed; LD2451 is communicating at 115200") : F("failed")));
    return true;
  } else
  if (equals(subCommand, F("factoryreset"))) {
    const bool success = factoryReset();
    addLog(success ? LOG_LEVEL_INFO : LOG_LEVEL_ERROR,
           concat(F("P182 : LD2451 factory reset "), success ? F("completed") : F("failed")));
    return true;
  }

# if P182_ADVANCED_FEATURES

  else
  if (equals(subCommand, F("resetcounts"))) {
    resetVehicleCounts();
    addLog(LOG_LEVEL_INFO, F("P182 : Vehicle counts reset"));
    return true;
  }
# endif // if P182_ADVANCED_FEATURES

  return false;
}

bool P182_data_struct::plugin_get_config_value(struct EventStruct *event, String& string)
{
  const String key = parseString(string, 1);

  string.clear();

  const Snapshot& snapshot         = activeSnapshot();
  const unsigned int speedUnitMPH  = _speedUnit == P182_SpeedUnit::MPH ? 1U : 0U;
  const unsigned int speedDecimals = (speedUnitMPH || _geometryCorrectionEnabled) ? 1U : 0U;

  if (equals(key, F("r_speed"))) {
    string += String(speedToSelectedUnit(outputSpeedKph(snapshot)), speedDecimals);
    return true;
  }

  if (equals(key, F("r_signedspd"))) {
    float value = speedToSelectedUnit(outputSpeedKph(snapshot));

    if (snapshot.valid && !outputApproaching(snapshot)) {
      value = -value;
    }
    string += String(value, speedDecimals);
    return true;
  }

  if (equals(key, F("r_spdunit"))) {
    string += (speedUnitMPH) ? F("MPH") : F("KPH");
    return true;
  }

  if (equals(key, F("r_rawspd"))) {
    string += String(speedToSelectedUnit(rawSpeedKph(snapshot)), speedUnitMPH);
    return true;
  }

  if (equals(key, F("r_rawsignedspd"))) {
    float value = speedToSelectedUnit(rawSpeedKph(snapshot));

    if (snapshot.valid && !snapshot.approaching) {
      value = -value;
    }
    string += String(value, speedUnitMPH);
    return true;
  }

  if (equals(key, F("r_dist"))) {
    string += snapshot.valid ? snapshot.distanceM : 0;
    return true;
  }

  if (equals(key, F("r_angle"))) {
    string += snapshot.valid ? snapshot.angleDeg : 0;
    return true;
  }

  if (equals(key, F("r_snr"))) {
    string += snapshot.valid ? snapshot.snr : 0;
    return true;
  }

  if (equals(key, F("r_dirraw"))) {
    if (!snapshot.valid) {
      string += F("-1");
    } else {
      string += snapshot.approaching ? '1' : '0';
    }
    return true;
  }

  if (equals(key, F("r_approaching"))) {
    string += (snapshot.valid && snapshot.approaching) ? '1' : '0';
    return true;
  }

  if (equals(key, F("r_tgtcnt"))) {
    string += _reportedTargetCount;
    return true;
  }

  if (equals(key, F("r_filttgtcnt"))) {
    string += _filteredTargetCount;
    return true;
  }

  if (equals(key, F("r_approachalarm"))) {
    string += _approachAlarm ? '1' : '0';
    return true;
  }

  if (equals(key, F("r_fwver"))) {
    string += _firmwareVersion;
    return true;
  }

  if (equals(key, F("r_maxdist"))) {
    string += _radarConfig.maxDistanceM;
    return true;
  }

  if (equals(key, F("r_minspdkph"))) {
    string += _radarConfig.minSpeedKph;
    return true;
  }

  if (equals(key, F("r_dir"))) {
    string += _radarConfig.direction;
    return true;
  }

  if (equals(key, F("r_notgtdelay"))) {
    string += _radarConfig.noTargetDelayS;
    return true;
  }

  if (equals(key, F("r_triggercnt"))) {
    string += _radarConfig.triggerCount;
    return true;
  }

  if (equals(key, F("r_sensitivity"))) {
    string += _radarConfig.sensitivity;
    return true;
  }

  if (equals(key, F("r_anglemin"))) {
    string += _angleMinDeg;
    return true;
  }

  if (equals(key, F("r_anglemax"))) {
    string += _angleMaxDeg;
    return true;
  }

  if (equals(key, F("r_geomcorr"))) {
    string += _geometryCorrectionEnabled ? '1' : '0';
    return true;
  }

  if (equals(key, F("r_perpoffset"))) {
    string += String(_perpendicularOffsetM, 1U);
    return true;
  }

  if (equals(key, F("r_geomvalid"))) {
    string += _geometryCorrectionValid ? '1' : '0';
    return true;
  }
# if P182_ADVANCED_FEATURES

  if (equals(key, F("r_peakspd"))) {
    string += String(speedToSelectedUnit(displayedVehiclePassSpeedKph()), 1U);
    return true;
  }

  if (equals(key, F("r_peaksignedspd"))) {
    const float passSpeedKph = displayedVehiclePassSpeedKph();
    float value              = speedToSelectedUnit(passSpeedKph);

    if ((passSpeedKph > 0.0f) && !displayedVehiclePassApproaching()) {
      value = -value;
    }
    string += String(value, 1U);
    return true;
  }

  if (equals(key, F("r_vehcnt"))) {
    string += _vehicleCount;
    return true;
  }

  if (equals(key, F("r_approachcnt"))) {
    string += _approachCount;
    return true;
  }

  if (equals(key, F("r_recedecnt"))) {
    string += _recedeCount;
    return true;
  }

  if (equals(key, F("r_passactive"))) {
    string += _vehiclePassActive ? '1' : '0';
    return true;
  }

  if (equals(key, F("r_passtimeout"))) {
    string += _passTimeoutMs;
    return true;
  }

  if (equals(key, F("r_distmin"))) {
    string += _minDistanceM;
    return true;
  }

  if (equals(key, F("r_distmax"))) {
    string += _maxDistanceM;
    return true;
  }
# endif // if P182_ADVANCED_FEATURES

  if (equals(key, F("r_mode"))) {
    string += static_cast<uint8_t>(_operatingMode);
    return true;
  }

  if (equals(key, F("r_tgtselect"))) {
    string += static_cast<uint8_t>(_targetSelection);
    return true;
  }

  if (equals(key, F("r_configvalid"))) {
    string += _radarConfig.valid ? '1' : '0';
    return true;
  }

  if (equals(key, F("r_frameage"))) {
    if (_lastValidFrameMs == 0) {
      string += -1;
    } else {
      string += timePassedSince(_lastValidFrameMs);
    }
    return true;
  }

  return false;
}

void P182_data_struct::logAll() const
{
  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Firmware: "), _firmwareVersion));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Radar config valid: "), _radarConfig.valid ? 1 : 0));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Max distance m: "), _radarConfig.maxDistanceM));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Radar direction: "), radarDirectionName(_radarConfig.direction)));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Min speed km/h: "), _radarConfig.minSpeedKph));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : No-target delay s: "), _radarConfig.noTargetDelayS));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Trigger count: "), _radarConfig.triggerCount));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Sensitivity: "), _radarConfig.sensitivity));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Operating mode: "), operatingModeName(_operatingMode)));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Target selection: "), targetSelectionName(_targetSelection)));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Target count: "), _reportedTargetCount));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Filtered target count: "), _filteredTargetCount));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Approach alarm: "), _approachAlarm ? 1 : 0));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Valid data frames: "), _validDataFrames));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Valid ACK frames: "), _validAckFrames));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Invalid frames: "), _invalidFrames));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Oversize frames: "), _oversizeFrames));

  {
    addLog(LOG_LEVEL_INFO,
           strformat(F("P182 : Config attempt/success/retry: %lu/%lu/%lu"),
                     _configAttempts,
                     _configSuccesses,
                     _configRetries));
    addLog(LOG_LEVEL_INFO,
           strformat(F("P182 : Command timeout/resume fail: %lu/%lu"),
                     _commandTimeouts,
                     _normalResumeFailures));
  }

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Geometry correction: "), _geometryCorrectionEnabled ? 1 : 0));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Perpendicular offset m: "), String(_perpendicularOffsetM, 1U)));

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Geometry correction valid: "), _geometryCorrectionValid ? 1 : 0));

# if P182_ADVANCED_FEATURES
  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Pass timeout ms: "), _passTimeoutMs));
  {
    addLog(LOG_LEVEL_INFO,
           strformat(F("P182 : ROI distance min/max m: %u/%u"),
                     _minDistanceM,
                     _maxDistanceM));
  }
  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Vehicle pass active: "), _vehiclePassActive ? 1 : 0));
  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Peak speed KPH: "), String(displayedVehiclePassSpeedKph(), 1U)));
  {
    addLog(LOG_LEVEL_INFO,
           strformat(F("P182 : Vehicle count total/approach/recede: %lu/%lu/%lu"),
                     _vehicleCount,
                     _approachCount,
                     _recedeCount));
  }
# endif // if P182_ADVANCED_FEATURES

  const Snapshot& snapshot =
    (_operatingMode == P182_OperatingMode::CAPTURED)
      ? _capturedSnapshot
      : _selectedSnapshot;

  addLog(LOG_LEVEL_INFO,
         concat(F("P182 : Selected/captured valid: "), snapshot.valid ? 1 : 0));

  if (snapshot.valid) {
    addLog(LOG_LEVEL_INFO,
           concat(F("P182 : Raw speed KPH: "), snapshot.speedKph));
    addLog(LOG_LEVEL_INFO,
           concat(F("P182 : Output speed KPH: "), String(outputSpeedKph(snapshot), 1U)));
    addLog(LOG_LEVEL_INFO,
           concat(F("P182 : Distance m: "), snapshot.distanceM));
    addLog(LOG_LEVEL_INFO,
           concat(F("P182 : Angle deg: "), snapshot.angleDeg));
    addLog(LOG_LEVEL_INFO,
           concat(F("P182 : SNR: "), snapshot.snr));
    addLog(LOG_LEVEL_INFO,
           concat(F("P182 : Approaching: "), snapshot.approaching ? 1 : 0));
  }
}

const __FlashStringHelper * P182_data_struct::radarDirectionName(uint8_t direction)
{
  switch (direction)
  {
    case 0: return F("Away only");
    case 1: return F("Approach only");
    case 2: return F("Both directions");
  }
  return F("Unknown");
}

const __FlashStringHelper * P182_data_struct::targetSelectionName(P182_TargetSelection selection)
{
  switch (selection)
  {
    case P182_TargetSelection::NEAREST:             return F("Nearest");
    case P182_TargetSelection::FASTEST:             return F("Fastest");
    case P182_TargetSelection::HIGHEST_SNR:         return F("Highest SNR");
    case P182_TargetSelection::FIRST_REPORTED:      return F("First reported");
    case P182_TargetSelection::FASTEST_APPROACHING: return F("Fastest approaching");
    case P182_TargetSelection::FASTEST_RECEDING:    return F("Fastest receding");
  }
  return F("Unknown");
}

const __FlashStringHelper * P182_data_struct::operatingModeName(P182_OperatingMode mode)
{
  switch (mode)
  {
    case P182_OperatingMode::CONTINUOUS: return F("Continuous");
    case P182_OperatingMode::CAPTURED:   return F("Captured");
  }
  return F("Unknown");
}

#endif // USES_P182
