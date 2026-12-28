#pragma once

#include "../Helpers/Misc.h"
#include "../../_Plugin_Helper.h"

#ifdef USES_P182

# ifndef P182_ADVANCED_FEATURES
#  ifdef LIMIT_BUILD_SIZE
#   define P182_ADVANCED_FEATURES 0
#  else // ifdef LIMIT_BUILD_SIZE
#   define P182_ADVANCED_FEATURES 1
#  endif // ifdef LIMIT_BUILD_SIZE
# endif // ifndef P182_ADVANCED_FEATURES

# define P182_NR_OUTPUT_VALUES 4

# if P182_ADVANCED_FEATURES
#  define P182_NR_OUTPUT_OPTIONS 17
# else
#  define P182_NR_OUTPUT_OPTIONS 11
# endif // if P182_ADVANCED_FEATURES

# define P182_NORMAL_BAUD    115200UL
# define P182_KPH_TO_MPH     0.6213711922f
# define P182_MIN_PUBLISH_MS 100UL

# define P182_QUERY1_CONFIG_POS       0
# define P182_SENSOR_TYPE_INDEX       4
# define P182_OPERATING_MODE_INDEX    5
# define P182_SPEED_UNIT_INDEX        6
# define P182_TARGET_SELECTION_INDEX  7

// PCONFIG_ULONG(0):
// bits  0..7  = minimum software target angle (signed int8_t)
// bits  8..15 = maximum software target angle (signed int8_t)
// bit      16 = generate events only when values changed
// bit      17 = geometry speed correction enabled
// PCONFIG_ULONG(1) = perpendicular offset in tenths of a meter (0..250)
// PCONFIG_ULONG(2), advanced build only:
// bits  0..15 = vehicle-pass completion timeout in ms (500..5000)
// bits 16..23 = minimum software target distance in meters (0..100)
// bits 24..31 = maximum software target distance in meters (0 = disabled, otherwise 1..100)
# define P182_RUNTIME_CONFIG_LONG_INDEX     0
# define P182_RUNTIME_CONFIG_MIN_ANGLE            0
# define P182_RUNTIME_CONFIG_MAX_ANGLE            8
# define P182_RUNTIME_CONFIG_GENERATE_EVENTS      16
# define P182_RUNTIME_CONFIG_GEOMETRY_SPEED_CORR  17

# define P182_GEOMETRY_OFFSET_LONG_INDEX    1
# if P182_ADVANCED_FEATURES
#  define P182_ADVANCED_CONFIG_LONG_INDEX 2
#  define P182_ADVANCED_CONFIG_VEHICLE_TIMEOUT 0
#  define P182_ADVANCED_CONFIG_MIN_TARGET_DIST 16
#  define P182_ADVANCED_CONFIG_MAX_TARGET_DIST 24
# endif // if P182_ADVANCED_FEATURES

# define P182_QUERY(b) PCONFIG(P182_QUERY1_CONFIG_POS + b)
# define P182_SENSOR_TYPE       PCONFIG(P182_SENSOR_TYPE_INDEX)
# define P182_OPERATING_MODE    PCONFIG(P182_OPERATING_MODE_INDEX)
# define P182_SPEED_UNIT        PCONFIG(P182_SPEED_UNIT_INDEX)
# define P182_TARGET_SELECTION  PCONFIG(P182_TARGET_SELECTION_INDEX)

# define P182_RUNTIME_CONFIG    PCONFIG_ULONG(P182_RUNTIME_CONFIG_LONG_INDEX)
# define P182_GET_MIN_TARGET_ANGLE    fromTwosComplement(get8BitFromUL(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_MIN_ANGLE), 8)
# define P182_SET_MIN_TARGET_ANGLE(b) set8BitToUL(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_MIN_ANGLE, toTwosComplement(b, 8))
# define P182_GET_MAX_TARGET_ANGLE    fromTwosComplement(get8BitFromUL(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_MAX_ANGLE), 8)
# define P182_SET_MAX_TARGET_ANGLE(b) set8BitToUL(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_MAX_ANGLE, toTwosComplement(b, 8))
# define P182_GET_GENERATE_EVENTS    bitRead(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_GENERATE_EVENTS)
# define P182_SET_GENERATE_EVENTS(b) bitWrite(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_GENERATE_EVENTS, b)
# define P182_GET_GEOMETRY_SPEED_CORR    bitRead(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_GEOMETRY_SPEED_CORR)
# define P182_SET_GEOMETRY_SPEED_CORR(b) bitWrite(P182_RUNTIME_CONFIG, P182_RUNTIME_CONFIG_GEOMETRY_SPEED_CORR, b)
# define P182_GEOMETRY_OFFSET   PCONFIG_ULONG(P182_GEOMETRY_OFFSET_LONG_INDEX)
# if P182_ADVANCED_FEATURES
#  define P182_ADVANCED_CONFIG  PCONFIG_ULONG(P182_ADVANCED_CONFIG_LONG_INDEX)
#  define P182_GET_VEHICLE_PASS_TIMEOUT    get16BitFromUL(P182_ADVANCED_CONFIG, P182_ADVANCED_CONFIG_VEHICLE_TIMEOUT)
#  define P182_SET_VEHICLE_PASS_TIMEOUT(b) set16BitToUL(P182_ADVANCED_CONFIG, P182_ADVANCED_CONFIG_VEHICLE_TIMEOUT, b)
#  define P182_GET_MIN_TARGET_DISTANCE    get8BitFromUL(P182_ADVANCED_CONFIG, P182_ADVANCED_CONFIG_MIN_TARGET_DIST)
#  define P182_SET_MIN_TARGET_DISTANCE(b) set8BitToUL(P182_ADVANCED_CONFIG, P182_ADVANCED_CONFIG_MIN_TARGET_DIST, b)
#  define P182_GET_MAX_TARGET_DISTANCE    get8BitFromUL(P182_ADVANCED_CONFIG, P182_ADVANCED_CONFIG_MAX_TARGET_DIST)
#  define P182_SET_MAX_TARGET_DISTANCE(b) set8BitToUL(P182_ADVANCED_CONFIG, P182_ADVANCED_CONFIG_MAX_TARGET_DIST, b)
# endif // if P182_ADVANCED_FEATURES

enum class P182_OutputValue : uint8_t {
  P182_OUTPUT_SPEED = 0,
  P182_OUTPUT_SIGNED_SPEED,
  P182_OUTPUT_DISTANCE,
  P182_OUTPUT_ANGLE,
  P182_OUTPUT_SNR,
  P182_OUTPUT_TARGET_COUNT,
  P182_OUTPUT_APPROACH_ALARM,
  P182_OUTPUT_RAW_SPEED,
  P182_OUTPUT_RAW_SIGNED_SPEED,
  P182_OUTPUT_FILTERED_TARGET_COUNT,
  P182_OUTPUT_GEOMETRY_CORRECTION_VALID,
# if P182_ADVANCED_FEATURES
  P182_OUTPUT_PEAK_SPEED,
  P182_OUTPUT_PEAK_SIGNED_SPEED,
  P182_OUTPUT_VEHICLE_COUNT,
  P182_OUTPUT_APPROACH_COUNT,
  P182_OUTPUT_RECEDE_COUNT,
  P182_OUTPUT_VEHICLE_PASS_ACTIVE,
# endif // if P182_ADVANCED_FEATURES

};

enum class P182_OperatingMode : uint8_t {
  CONTINUOUS = 0,
  CAPTURED   = 1

};

enum class P182_SpeedUnit : uint8_t {
  KPH = 0,
  MPH = 1

};

enum class P182_TargetSelection : uint8_t {
  NEAREST = 0,
  FASTEST,
  HIGHEST_SNR,
  FIRST_REPORTED,
  FASTEST_APPROACHING,
  FASTEST_RECEDING

};

struct P182_Target {
  bool    valid        = false;
  int8_t  angleDeg     = 0;
  uint8_t distanceM    = 0;
  uint8_t directionRaw = 0;
  bool    approaching  = false;
  uint8_t speedKph     = 0;
  uint8_t snr          = 0;

};

struct P182_RadarConfig {
  bool    valid          = false;
  uint8_t maxDistanceM   = 0;
  uint8_t direction      = 0;
  uint8_t minSpeedKph    = 0;
  uint8_t noTargetDelayS = 0;
  uint8_t triggerCount   = 0;
  uint8_t sensitivity    = 0;

};

class P182_data_struct : public PluginTaskData_base
{
public:

  P182_data_struct(ESPEasySerialPort portType,
                   int8_t            rxPin,
                   int8_t            txPin);
  ~P182_data_struct();

  bool connectSerial(uint32_t baud = P182_NORMAL_BAUD);
  void disconnectSerial();
  bool isRunning() const;

  void setRuntimeSettings(struct EventStruct  *event,
                          P182_OperatingMode   operatingMode,
                          P182_SpeedUnit       speedUnit,
                          P182_TargetSelection targetSelection,
                          int8_t               angleMinDeg,
                          int8_t               angleMaxDeg,
                          bool                 updateDiffOnly,
                          bool                 geometryCorrectionEnabled,
                          float                perpendicularOffsetM);

# if P182_ADVANCED_FEATURES
  void        setAdvancedSettings(uint16_t passTimeoutMs,
                                  uint8_t  minDistanceM,
                                  uint8_t  maxDistanceM);
  static void saveVehicleSessionState(taskIndex_t             taskIndex,
                                      const P182_data_struct *data);
  static void restoreVehicleSessionState(taskIndex_t       taskIndex,
                                         P182_data_struct *data);
# endif // if P182_ADVANCED_FEATURES

  uint8_t outputOption(uint8_t index) const
  {
    return index < P182_NR_OUTPUT_VALUES ? _outputOptions[index] : static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_SPEED);
  }

  P182_SpeedUnit speedUnit() const { return _speedUnit; }

  bool           processSensor(struct EventStruct *event);
  bool           plugin_read(struct EventStruct *event);
  bool           plugin_write(struct EventStruct *event,
                              const String      & string);
  bool           plugin_get_config_value(struct EventStruct *event,
                                         String            & string);

  bool           refreshRadarConfiguration();
  bool           writeRadarConfiguration(uint8_t maxDistanceM,
                                         uint8_t direction,
                                         uint8_t minSpeedKph,
                                         uint8_t noTargetDelayS,
                                         uint8_t triggerCount,
                                         uint8_t sensitivity);
  bool    factoryReset();
  bool    recoverFactoryBaud();

  bool    radarConfigValid() const    { return _radarConfig.valid; }

  bool    firmwareValid() const       { return _firmwareValid; }

  String  firmwareVersion() const     { return _firmwareVersion; }

  uint8_t radarMaxDistanceM() const   { return _radarConfig.maxDistanceM; }

  uint8_t radarDirection() const      { return _radarConfig.direction; }

  uint8_t radarMinSpeedKph() const    { return _radarConfig.minSpeedKph; }

  uint8_t radarNoTargetDelayS() const { return _radarConfig.noTargetDelayS; }

  uint8_t radarTriggerCount() const   { return _radarConfig.triggerCount; }

  uint8_t radarSensitivity() const    { return _radarConfig.sensitivity; }

private:

  static constexpr uint8_t P182_MAX_TARGETS               = 8;
  static constexpr uint16_t P182_MAX_FRAME_PAYLOAD        = 64;
  static constexpr uint16_t P182_MAX_BYTES_PER_CALL       = 512;
  static constexpr uint32_t P182_ACK_TIMEOUT_MS           = 300;
  static constexpr uint32_t P182_NORMAL_RESUME_TIMEOUT_MS = 1500;
  static constexpr uint8_t P182_CONFIG_RETRIES            = 3;
  static constexpr float P182_MAX_GEOMETRY_FACTOR         = 2.0f;

# if P182_ADVANCED_FEATURES

public:

  static constexpr uint16_t P182_DEFAULT_PASS_TIMEOUT_MS = 1000;
  static constexpr uint16_t P182_MIN_PASS_TIMEOUT_MS     = 500;
  static constexpr uint16_t P182_MAX_PASS_TIMEOUT_MS     = 5000;

private:

# endif // if P182_ADVANCED_FEATURES

  enum class ParserState : uint8_t {
    FIND_HEADER,
    READ_LENGTH_LO,
    READ_LENGTH_HI,
    READ_PAYLOAD,
    READ_TAIL

  };

  enum class FrameType : uint8_t {
    NONE,
    DATA,
    COMMAND_ACK

  };

  struct Snapshot {
    bool    valid       = false;
    int8_t  angleDeg    = 0;
    uint8_t distanceM   = 0;
    bool    approaching = false;
    uint8_t speedKph    = 0;
    uint8_t snr         = 0;

  };

  ESPEasySerialPort _portType;
  int8_t _rxPin;
  int8_t _txPin;
  ESPeasySerial *_serial = nullptr;
  bool _serialRunning    = false;
  bool _commandBusy      = false;

  uint8_t _outputOptions[P182_NR_OUTPUT_VALUES]{};
  P182_OperatingMode _operatingMode     = P182_OperatingMode::CONTINUOUS;
  P182_SpeedUnit _speedUnit             = P182_SpeedUnit::KPH;
  P182_TargetSelection _targetSelection = P182_TargetSelection::NEAREST;
  int8_t _angleMinDeg                   = -90;
  int8_t _angleMaxDeg                   = 90;
  bool _updateDiffOnly                  = true;
  bool _geometryCorrectionEnabled       = false;
  float _perpendicularOffsetM           = 0.0f;

# if P182_ADVANCED_FEATURES
  uint16_t _passTimeoutMs = P182_DEFAULT_PASS_TIMEOUT_MS;
  uint8_t _minDistanceM   = 0;
  uint8_t _maxDistanceM   = 0;
# endif // if P182_ADVANCED_FEATURES

  ParserState _parserState                 = ParserState::FIND_HEADER;
  FrameType _frameType                     = FrameType::NONE;
  uint32_t _headerWindow                   = 0;
  uint16_t _payloadLength                  = 0;
  uint16_t _payloadIndex                   = 0;
  uint8_t _payload[P182_MAX_FRAME_PAYLOAD] = {};
  uint8_t _tail[4]                         = {};
  uint8_t _tailIndex                       = 0;

  P182_Target _targets[P182_MAX_TARGETS];
  uint8_t _reportedTargetCount = 0;
  uint8_t _parsedTargetCount   = 0;
  uint8_t _filteredTargetCount = 0;
  bool _approachAlarm          = false;
  Snapshot _selectedSnapshot;
  Snapshot _capturedSnapshot;
  bool _captureEpisodeActive = false;

  float _heldCorrectedSpeedKph   = 0.0f;
  bool _heldCorrectedApproaching = true;
  bool _hasHeldCorrectedSpeed    = false;
  bool _geometryCorrectionValid  = false;

# if P182_ADVANCED_FEATURES
  bool _vehiclePassActive      = false;
  bool _vehiclePassApproaching = true;
  Snapshot _vehicleTrackSnapshot;
  uint32_t _vehicleLastSeenMs   = 0;
  float _passTopSpeedsKph[3]    = { 0.0f, 0.0f, 0.0f };
  uint8_t _passSpeedSampleCount = 0;
  float _radarPeakSpeedKph      = 0.0f;
  bool _radarPeakApproaching    = true;
  uint32_t _vehicleCount        = 0;
  uint32_t _approachCount       = 0;
  uint32_t _recedeCount         = 0;
# endif // if P182_ADVANCED_FEATURES

  bool _pendingPublish                        = false;
  uint32_t _lastPublishMs                     = 0;
  float _lastPublished[P182_NR_OUTPUT_VALUES] = { NAN, NAN, NAN, NAN };

  P182_RadarConfig _radarConfig;
  String _firmwareVersion;
  bool _firmwareValid = false;

  uint32_t _validDataFrames  = 0;
  uint32_t _validAckFrames   = 0;
  uint32_t _invalidFrames    = 0;
  uint32_t _oversizeFrames   = 0;
  uint32_t _lastValidFrameMs = 0;

  uint32_t _configAttempts       = 0;
  uint32_t _configSuccesses      = 0;
  uint32_t _configRetries        = 0;
  uint32_t _commandTimeouts      = 0;
  uint32_t _normalResumeFailures = 0;

  uint16_t _lastAckCommand   = 0;
  uint16_t _lastAckStatus    = 0xFFFF;
  uint8_t _lastAckData[16]   = {};
  uint8_t _lastAckDataLength = 0;
  uint32_t _ackSequence      = 0;

  void     resetParser();
  void     consumeByte(uint8_t value);
  void     dispatchFrame();
  void     handleDataFrame(const uint8_t *data,
                           uint16_t       length);
  void     handleAckFrame(const uint8_t *data,
                          uint16_t       length);

  uint16_t drainSerial();
  void     clearInput();

  bool     sendCommand(uint16_t       command,
                       const uint8_t *params,
                       uint8_t        paramLength);
  bool     sendCommandAndWait(uint16_t       command,
                              const uint8_t *params,
                              uint8_t        paramLength,
                              uint8_t       *replyData     = nullptr,
                              uint8_t       *replyLength   = nullptr,
                              uint8_t        replyCapacity = 0,
                              uint32_t       timeoutMs     = P182_ACK_TIMEOUT_MS);

  bool            enterConfigMode();
  bool            exitConfigMode();
  bool            restartRadar();
  bool            beginConfigTransaction();
  bool            endConfigTransaction();
  bool            waitForNormalData(uint32_t startFrameCount,
                                    uint32_t timeoutMs);
  void            invalidateRadarConfiguration();

  bool            readFirmware(String& version);
  bool            readTargetConfiguration(P182_RadarConfig& config);
  bool            readSensitivityConfiguration(P182_RadarConfig& config);

  bool            setSerialBaud(uint32_t baud);
  static uint32_t baudFromIndex(uint16_t index);

  bool            targetPassesFilter(const P182_Target& target) const;
  bool            chooseTarget(P182_Target& target) const;
  void            updateSnapshots();
  void            clearContinuousSnapshot();
  static Snapshot makeSnapshot(const P182_Target& target);

  const Snapshot& activeSnapshot() const;
  bool            calculateCorrectedSpeedKph(const Snapshot& snapshot,
                                             float         & correctedSpeedKph) const;
  void            updateGeometryCorrectionState(const Snapshot& snapshot);
  float           outputSpeedKph(const Snapshot& snapshot) const;
  bool            outputApproaching(const Snapshot& snapshot) const;
  float           rawSpeedKph(const Snapshot& snapshot) const;
  float           speedToSelectedUnit(float speedKph) const;
  float           getOutputValue(uint8_t outputOption) const;
  void            copyOutputsToUserVar(struct EventStruct *event) const;
  bool            outputsChanged(struct EventStruct *event) const;
  void            storePublishedOutputs(struct EventStruct *event);
  void            maybePublish(struct EventStruct *event);

# if P182_ADVANCED_FEATURES
  bool            vehicleTargetMatches(const Snapshot& candidate,
                                       uint32_t        nowMs) const;
  void            startVehiclePass(const Snapshot& candidate,
                                   uint32_t        nowMs);
  void            addVehiclePassSpeedSample(const Snapshot& candidate);
  void            updateVehiclePass(const Snapshot& candidate,
                                    bool            hasSelectedTarget);
  bool            checkVehiclePassTimeout();
  void            completeVehiclePass();
  float           vehiclePassSpeedEstimateKph() const;
  float           displayedVehiclePassSpeedKph() const;
  bool            displayedVehiclePassApproaching() const;
  void            resetVehicleCounts();
# endif // if P182_ADVANCED_FEATURES

  void            logAll() const;

public:

  static const __FlashStringHelper* radarDirectionName(uint8_t direction);
  static const __FlashStringHelper* targetSelectionName(P182_TargetSelection selection);
  static const __FlashStringHelper* operatingModeName(P182_OperatingMode mode);
}; // class P182_data_struct

#endif // USES_P182
