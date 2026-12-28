#include "_Plugin_Helper.h"

#ifdef USES_P182

// #######################################################################################################
// ############################ Plugin 182 Presence - LD2451 Radar #######################################
// #######################################################################################################

/**
 * Hi-Link LD2451 24 GHz radar plugin for presence, target motion and speed measurement.
 *
 * The LD2451 reports target distance, angle, direction, speed and SNR over a fixed
 * 115200 baud serial connection. P182 provides selectable target reporting, software
 * filtering, raw and signed speed values, geometry speed correction, guarded radar
 * configuration and communication diagnostics. Hardware UART operation is required.
 *
 * Build options:
 *   USES_P182
 *     Includes Plugin 182 in the build.
 *
 *   P182_ADVANCED_FEATURES
 *     Numeric 0/1 feature switch. Advanced features default to enabled except
 *     when LIMIT_BUILD_SIZE is active; Custom.h can explicitly override either
 *     default. Adds vehicle-pass tracking, pass-speed estimation, software
 *     distance/ROI filtering and vehicle counting.
 *
 * Advanced vehicle-pass speed is derived from the median of the three highest valid
 * pass-speed samples. New passes increment total, approaching and receding vehicle counts.
 *
 * Changelog:
 * 2026-10-12 thomastech: Centralized advanced-setting access and aligned signed-angle conversion with ESPEasy helpers.
 * 2026-10-08 thomastech: Preserve vehicle-pass session values across Device-page settings saves.
 * 2026-10-08 thomastech: Aligned Device-page guidance and custom-build documentation for upstream review.
 * 2026-09-20 tonhuisman: Code review, several changes and moved more stuff to P182_data_struct.h
 * 2026-08-24 thomastech: Shortened value names and count vehicles when a pass begins.
 * 2026-08-21 thomastech: Created LD2451 Plugin for radar speed applications.
 */

# include "src/PluginStructs/P182_data_struct.h"

# define PLUGIN_182
# define PLUGIN_ID_182 182
# define PLUGIN_NAME_182 "Presence - HLK-LD2451 Radar Speed Sensor"

const __FlashStringHelper* Plugin_182_valuename(uint8_t valueIndex, bool display)
{
  switch (static_cast<P182_OutputValue>(valueIndex))
  {
    case P182_OutputValue::P182_OUTPUT_SPEED:
      return display ? F("Speed") : F("Speed");
    case P182_OutputValue::P182_OUTPUT_SIGNED_SPEED:
      return display ? F("Signed speed") : F("SignedSpd");
    case P182_OutputValue::P182_OUTPUT_DISTANCE:
      return display ? F("Distance") : F("Dist");
    case P182_OutputValue::P182_OUTPUT_ANGLE:
      return display ? F("Angle") : F("Angle");
    case P182_OutputValue::P182_OUTPUT_SNR:
      return display ? F("SNR") : F("SNR");
    case P182_OutputValue::P182_OUTPUT_TARGET_COUNT:
      return display ? F("Target count") : F("TgtCnt");
    case P182_OutputValue::P182_OUTPUT_APPROACH_ALARM:
      return display ? F("Approach alarm") : F("Approach");
    case P182_OutputValue::P182_OUTPUT_RAW_SPEED:
      return display ? F("Raw speed") : F("RawSpd");
    case P182_OutputValue::P182_OUTPUT_RAW_SIGNED_SPEED:
      return display ? F("Raw signed speed") : F("RawSignedSpd");
    case P182_OutputValue::P182_OUTPUT_FILTERED_TARGET_COUNT:
      return display ? F("Filtered target count") : F("FiltTgtCnt");
    case P182_OutputValue::P182_OUTPUT_GEOMETRY_CORRECTION_VALID:
      return display ? F("Geometry correction valid") : F("GeomValid");
# if P182_ADVANCED_FEATURES
    case P182_OutputValue::P182_OUTPUT_PEAK_SPEED:
      return display ? F("Peak speed") : F("PeakSpd");
    case P182_OutputValue::P182_OUTPUT_PEAK_SIGNED_SPEED:
      return display ? F("Peak signed speed") : F("PeakSignedSpd");
    case P182_OutputValue::P182_OUTPUT_VEHICLE_COUNT:
      return display ? F("Vehicle count") : F("VehCnt");
    case P182_OutputValue::P182_OUTPUT_APPROACH_COUNT:
      return display ? F("Approach count") : F("ApproachCnt");
    case P182_OutputValue::P182_OUTPUT_RECEDE_COUNT:
      return display ? F("Recede count") : F("RecedeCnt");
    case P182_OutputValue::P182_OUTPUT_VEHICLE_PASS_ACTIVE:
      return display ? F("Vehicle pass active") : F("PassActive");
# endif // if P182_ADVANCED_FEATURES
  }

  return F("Unknown");
}

boolean Plugin_182(uint8_t function, struct EventStruct *event, String& string)
{
  boolean success = false;

  switch (function)
  {
    case PLUGIN_DEVICE_ADD:
    {
      auto& dev = Device[++deviceCount];
      dev.Number             = PLUGIN_ID_182;
      dev.Type               = DEVICE_TYPE_SERIAL;
      dev.VType              = Sensor_VType::SENSOR_TYPE_SINGLE;
      dev.ValueCount         = P182_NR_OUTPUT_VALUES;
      dev.OutputDataType     = Output_Data_type_t::Simple;
      dev.FormulaOption      = true;
      dev.SendDataOption     = true;
      dev.PluginStats        = true;
      dev.ExitTaskBeforeSave = false;
      dev.CustomVTypeVar     = true;
      dev.SerialPortsAllowed = INCLUDE_HW_SERIAL | INCLUDE_I2C_SERIAL;
      break;
    }

    case PLUGIN_GET_DEVICENAME:
    {
      string = F(PLUGIN_NAME_182);
      break;
    }

    case PLUGIN_GET_DEVICEVALUENAMES:
    {
      const P182_SpeedUnit unit = static_cast<P182_SpeedUnit>(P182_SPEED_UNIT);

      for (uint8_t i = 0; i < VARS_PER_TASK; ++i) {
        if (i < P182_NR_OUTPUT_VALUES) {
          P182_OutputValue option = static_cast<P182_OutputValue>(P182_QUERY(i));

          if (P182_QUERY(i) >= P182_NR_OUTPUT_OPTIONS) {
            option = P182_OutputValue::P182_OUTPUT_SPEED;
          }
          ExtraTaskSettings.setTaskDeviceValueName(i, Plugin_182_valuename(static_cast<uint8_t>(option), false));
          bool oneDecimal =
            (((option == P182_OutputValue::P182_OUTPUT_SPEED) ||
              (option == P182_OutputValue::P182_OUTPUT_SIGNED_SPEED) ||
              (option == P182_OutputValue::P182_OUTPUT_RAW_SPEED) ||
              (option == P182_OutputValue::P182_OUTPUT_RAW_SIGNED_SPEED)) &&
             ((unit == P182_SpeedUnit::MPH) ||
              (((option == P182_OutputValue::P182_OUTPUT_SPEED) || (option == P182_OutputValue::P182_OUTPUT_SIGNED_SPEED)) &&
               P182_GET_GEOMETRY_SPEED_CORR)));
# if P182_ADVANCED_FEATURES

          if ((option == P182_OutputValue::P182_OUTPUT_PEAK_SPEED) ||
              (option == P182_OutputValue::P182_OUTPUT_PEAK_SIGNED_SPEED)) {
            oneDecimal = true;
          }
# endif // if P182_ADVANCED_FEATURES
          ExtraTaskSettings.TaskDeviceValueDecimals[i] = oneDecimal ? 1 : 0;
        } else {
          ExtraTaskSettings.clearTaskDeviceValueName(i);
        }
      }
      break;
    }

    case PLUGIN_GET_DEVICEGPIONAMES:
    {
      serialHelper_getGpioNames(event);
      break;
    }

# if FEATURE_MQTT_DISCOVER || FEATURE_CUSTOM_TASKVAR_VTYPE
    case PLUGIN_GET_DISCOVERY_VTYPES:
    {
#  if FEATURE_CUSTOM_TASKVAR_VTYPE

      for (uint8_t i = 0; i < event->Par5; ++i) {
        event->ParN[i] = ExtraTaskSettings.getTaskVarCustomVType(i);
      }
#  else // if FEATURE_CUSTOM_TASKVAR_VTYPE
      event->Par1 = static_cast<int>(Sensor_VType::SENSOR_TYPE_NONE);
#  endif // if FEATURE_CUSTOM_TASKVAR_VTYPE
      success = true;
      break;
    }
# endif // if FEATURE_MQTT_DISCOVER || FEATURE_CUSTOM_TASKVAR_VTYPE

    case PLUGIN_WEBFORM_SHOW_CONFIG:
    {
      string += serialHelper_getSerialTypeLabel(event);
      success = true;
      break;
    }

    case PLUGIN_GET_DEVICEVALUECOUNT:
    {
      const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

      event->Par1 = valueCount;
      success     = true;
      break;
    }

    case PLUGIN_GET_DEVICEVTYPE:
    {
      event->sensorType = static_cast<Sensor_VType>(P182_SENSOR_TYPE);
      event->idx        = P182_SENSOR_TYPE_INDEX;
      success           = true;
      break;
    }

    case PLUGIN_SET_DEFAULTS:
    {
      P182_QUERY(0)         = static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_SPEED);
      P182_QUERY(1)         = static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_DISTANCE);
      P182_QUERY(2)         = static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_ANGLE);
      P182_QUERY(3)         = static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_SNR);
      P182_SENSOR_TYPE      = static_cast<uint8_t>(Sensor_VType::SENSOR_TYPE_QUAD);
      P182_OPERATING_MODE   = static_cast<uint8_t>(P182_OperatingMode::CONTINUOUS);
      P182_SPEED_UNIT       = static_cast<uint8_t>(P182_SpeedUnit::KPH);
      P182_TARGET_SELECTION = static_cast<uint8_t>(P182_TargetSelection::NEAREST);

      P182_RUNTIME_CONFIG = 0;
      P182_SET_MIN_TARGET_ANGLE(-90);
      P182_SET_MAX_TARGET_ANGLE(90);
      P182_SET_GENERATE_EVENTS(true);
      P182_GEOMETRY_OFFSET = 0;
# if P182_ADVANCED_FEATURES
      P182_ADVANCED_CONFIG = 0;
      P182_SET_VEHICLE_PASS_TIMEOUT(P182_data_struct::P182_DEFAULT_PASS_TIMEOUT_MS);
# endif // if P182_ADVANCED_FEATURES

# if FEATURE_TASKVALUE_UNIT_OF_MEASURE

      const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

      for (uint8_t i = 0; i < valueCount; ++i) {
        ExtraTaskSettings.setTaskVarUnitOfMeasure(i, 0);
      }
# endif // if FEATURE_TASKVALUE_UNIT_OF_MEASURE
      success = true;
      break;
    }

    case PLUGIN_WEBFORM_LOAD_OUTPUT_SELECTOR:
    {
      String options[P182_NR_OUTPUT_OPTIONS];

      for (uint8_t option = 0; option < P182_NR_OUTPUT_OPTIONS; ++option) {
        options[option] = Plugin_182_valuename(option, true);
      }

      const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

      for (uint8_t i = 0; i < valueCount; ++i) {
        sensorTypeHelper_loadOutputSelector(event,
                                            P182_QUERY1_CONFIG_POS + i,
                                            i,
                                            P182_NR_OUTPUT_OPTIONS,
                                            options);
      }

      success = true;
      break;
    }

    case PLUGIN_WEBFORM_LOAD:
    {
      {
        const __FlashStringHelper *options[] = {
          P182_data_struct::operatingModeName(P182_OperatingMode::CONTINUOUS),
          P182_data_struct::operatingModeName(P182_OperatingMode::CAPTURED),
        };
        const int optionValues[] = {
          static_cast<int>(P182_OperatingMode::CONTINUOUS),
          static_cast<int>(P182_OperatingMode::CAPTURED),
        };
        const FormSelectorOptions selector(NR_ELEMENTS(optionValues), options, optionValues);
        selector.addFormSelector(F("Operating mode"),
                                 F("_mode"),
                                 P182_OPERATING_MODE);
      }

      {
        const __FlashStringHelper *options[] = {
          F("KPH"),
          F("MPH")
        };
        const int optionValues[] = {
          static_cast<int>(P182_SpeedUnit::KPH),
          static_cast<int>(P182_SpeedUnit::MPH)
        };
        const FormSelectorOptions selector(NR_ELEMENTS(optionValues), options, optionValues);
        selector.addFormSelector(F("Speed units"),
                                 F("_units"),
                                 P182_SPEED_UNIT);
      }

      {
        const __FlashStringHelper *options[] = {
          P182_data_struct::targetSelectionName(P182_TargetSelection::NEAREST),
          P182_data_struct::targetSelectionName(P182_TargetSelection::FASTEST),
          P182_data_struct::targetSelectionName(P182_TargetSelection::HIGHEST_SNR),
          P182_data_struct::targetSelectionName(P182_TargetSelection::FIRST_REPORTED),
          P182_data_struct::targetSelectionName(P182_TargetSelection::FASTEST_APPROACHING),
          P182_data_struct::targetSelectionName(P182_TargetSelection::FASTEST_RECEDING),
        };
        const int optionValues[] = {
          static_cast<int>(P182_TargetSelection::NEAREST),
          static_cast<int>(P182_TargetSelection::FASTEST),
          static_cast<int>(P182_TargetSelection::HIGHEST_SNR),
          static_cast<int>(P182_TargetSelection::FIRST_REPORTED),
          static_cast<int>(P182_TargetSelection::FASTEST_APPROACHING),
          static_cast<int>(P182_TargetSelection::FASTEST_RECEDING),
        };
        const FormSelectorOptions selector(NR_ELEMENTS(optionValues), options, optionValues);
        selector.addFormSelector(F("Target selection"),
                                 F("_target"),
                                 P182_TARGET_SELECTION);
      }

      addFormCheckBox(F("Generate Events only when changed"),
                      F("_diff"),
                      P182_GET_GENERATE_EVENTS);

# if P182_ADVANCED_FEATURES
      addFormSubHeader(F("Target filtering / ROI"));
# else
      addFormSubHeader(F("Target filtering"));
# endif // if P182_ADVANCED_FEATURES
      addFormNumericBox(F("Minimum target angle"),
                        F("_amin"),
                        P182_GET_MIN_TARGET_ANGLE,
                        -90,
                        90);
      addUnit(F("degrees"));
      addFormNumericBox(F("Maximum target angle"),
                        F("_amax"),
                        P182_GET_MAX_TARGET_ANGLE,
                        -90,
                        90);
      addUnit(F("degrees"));
# if P182_ADVANCED_FEATURES
      {
        addFormNumericBox(F("Minimum target distance"),
                          F("_dmin"),
                          P182_GET_MIN_TARGET_DISTANCE,
                          0,
                          100);
        addUnit(F("m"));
        addFormNumericBox(F("Maximum target distance"),
                          F("_dmax"),
                          P182_GET_MAX_TARGET_DISTANCE,
                          0,
                          100);
        addUnit(F("m"));
      }
      addFormNote(F("Angle and distance limits form the software ROI. Max distance 0 disables its upper limit."));
# else // if P182_ADVANCED_FEATURES
      addFormNote(F("The angle limits are a software filter. They do not change the radar RF beam width."));
# endif // if P182_ADVANCED_FEATURES

      addFormSubHeader(F("Speed correction"));
      addFormCheckBox(F("Geometry speed correction"),
                      F("_geom"),
                      P182_GET_GEOMETRY_SPEED_CORR);
      {
        const long  offsetTenths = P182_GEOMETRY_OFFSET;
        const float offsetM      = ((offsetTenths >= 0) && (offsetTenths <= 250))
          ? offsetTenths / 10.0f
          : 0.0f;
        addFormFloatNumberBox(F("Perpendicular offset to target path"),
                              F("_offset"),
                              offsetM,
                              0.0f, 25.0f, 1U, 0.1f);
        addUnit(F("m"));
      }
      addFormNote(F("Offset 0.0 to 25.0 m. Raw speed remains uncorrected."));

# if P182_ADVANCED_FEATURES
      addFormSubHeader(F("Vehicle-pass processing"));
      {
        uint16_t passTimeoutMs = P182_GET_VEHICLE_PASS_TIMEOUT;

        if ((passTimeoutMs < P182_data_struct::P182_MIN_PASS_TIMEOUT_MS) || (passTimeoutMs > P182_data_struct::P182_MAX_PASS_TIMEOUT_MS)) {
          passTimeoutMs = P182_data_struct::P182_DEFAULT_PASS_TIMEOUT_MS;
        }
        addFormNumericBox(F("Pass completion timeout"),
                          F("_passtimeout"),
                          passTimeoutMs,
                          P182_data_struct::P182_MIN_PASS_TIMEOUT_MS,
                          P182_data_struct::P182_MAX_PASS_TIMEOUT_MS);
        addUnit(F("ms"));
      }
      addFormNote(F("A pass ends after the selected target is absent for this interval."));
# endif // if P182_ADVANCED_FEATURES

      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

      addFormSubHeader(F("LD2451 radar settings"));

      if (nullptr != P182_data) {
        // Always try to read the physical radar before presenting writable settings.
        P182_data->refreshRadarConfiguration();

        if (P182_data->firmwareValid()) {
          addFormNote(concat(F("Firmware: "), P182_data->firmwareVersion()));
        }

        if (P182_data->radarConfigValid()) {
          addFormNumericBox(F("Maximum detection distance"),
                            F("_maxdist"),
                            P182_data->radarMaxDistanceM(),
                            10,
                            100);
          addUnit(F("m"));

          {
            const __FlashStringHelper *options[] = {
              P182_data_struct::radarDirectionName(0),
              P182_data_struct::radarDirectionName(1),
              P182_data_struct::radarDirectionName(2),
            };
            const int optionValues[] = { 0, 1, 2 };
            const FormSelectorOptions selector(NR_ELEMENTS(optionValues), options, optionValues);
            selector.addFormSelector(F("Radar direction"),
                                     F("_rdir"),
                                     P182_data->radarDirection());
          }

          addFormNumericBox(F("Minimum detection speed"),
                            F("_minspeed"),
                            P182_data->radarMinSpeedKph(),
                            0,
                            120);
          addUnit(F("km/h"));

          addFormNumericBox(F("No-target delay"),
                            F("_delay"),
                            P182_data->radarNoTargetDelayS(),
                            0,
                            255);
          addUnit(F("s"));

          addFormNumericBox(F("Cumulative trigger count"),
                            F("_trigger"),
                            P182_data->radarTriggerCount(),
                            1,
                            10);

          {
            const int optionValues[] = { 0, 3, 4, 5, 6, 7, 8 };
            FormSelectorOptions selector(NR_ELEMENTS(optionValues), optionValues);
            selector.default_index = 0;
            selector.addFormSelector(F("SNR sensitivity threshold"),
                                     F("_sens"),
                                     P182_data->radarSensitivity());
          }
          addFormNote(F("0 = default (level 4); 3 = most sensitive; higher levels reduce sensitivity."));

          addFormCheckBox(F("Modify sensor settings"),
                          F("_modify"),
                          false);
          addFormNote(F("Radar settings are written only when this option is checked."));
        } else {
          addFormNote(F("Radar settings unavailable until LD2451 communication is established."));
        }
      } else {
        addFormNote(F("Task not initialized; live radar settings unavailable."));
      }

      success = true;
      break;
    }

    case PLUGIN_WEBFORM_SAVE:
    {
      // Save output selector parameters.
      for (uint8_t i = 0; i < P182_NR_OUTPUT_VALUES; ++i) {
        const uint8_t pconfigIndex = i + P182_QUERY1_CONFIG_POS;
        const uint8_t choice       = P182_QUERY(i);
        sensorTypeHelper_saveOutputSelector(event, pconfigIndex, i, Plugin_182_valuename(choice, false));
      }
      P182_OPERATING_MODE   = getFormItemInt(F("_mode"));
      P182_SPEED_UNIT       = getFormItemInt(F("_units"));
      P182_TARGET_SELECTION = getFormItemInt(F("_target"));

      {
        int angleMin = constrain(getFormItemInt(F("_amin")), -90, 90);
        int angleMax = constrain(getFormItemInt(F("_amax")), -90, 90);

        if (angleMin > angleMax) {
          std::swap(angleMin, angleMax);
        }

        P182_SET_MIN_TARGET_ANGLE(angleMin);
        P182_SET_MAX_TARGET_ANGLE(angleMax);
        P182_SET_GENERATE_EVENTS(isFormItemChecked(F("_diff")));
        P182_SET_GEOMETRY_SPEED_CORR(isFormItemChecked(F("_geom")));

        const float offsetM = constrain(getFormItemFloat(F("_offset")), 0.0f, 25.0f);
        P182_GEOMETRY_OFFSET = static_cast<long>(roundf(offsetM * 10.0f));
      }

# if P182_ADVANCED_FEATURES
      {
        const uint16_t passTimeoutMs = constrain(getFormItemInt(F("_passtimeout")),
                                                 P182_data_struct::P182_MIN_PASS_TIMEOUT_MS,
                                                 P182_data_struct::P182_MAX_PASS_TIMEOUT_MS);
        uint8_t minDistance = constrain(getFormItemInt(F("_dmin")),        0,   100);
        uint8_t maxDistance = constrain(getFormItemInt(F("_dmax")),        0,   100);

        if ((maxDistance != 0) && (minDistance > maxDistance)) {
          std::swap(minDistance, maxDistance);
        }

        P182_SET_VEHICLE_PASS_TIMEOUT(passTimeoutMs);
        P182_SET_MIN_TARGET_DISTANCE(minDistance);
        P182_SET_MAX_TARGET_DISTANCE(maxDistance);
      }
# endif // if P182_ADVANCED_FEATURES

      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

# if P182_ADVANCED_FEATURES
      P182_data_struct::saveVehicleSessionState(event->TaskIndex, P182_data);
# endif // if P182_ADVANCED_FEATURES

      if (nullptr != P182_data) {
        {
# if FEATURE_TASKVALUE_UNIT_OF_MEASURE
          const uint8_t valueCount = getValueCountFromSensorType(static_cast<Sensor_VType>(P182_SENSOR_TYPE));

          const P182_SpeedUnit newSpeedUnit =
            static_cast<P182_SpeedUnit>(P182_SPEED_UNIT);

          for (uint8_t i = 0; i < valueCount; ++i) {
            const uint8_t option             = P182_QUERY(i);
            const bool    measurementChanged = P182_data->outputOption(i) != option;
            const bool    speedUnitChanged   =
              (P182_data->speedUnit() != newSpeedUnit) &&
              ((option == static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_SPEED)) ||
               (option == static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_SIGNED_SPEED)) ||
               (option == static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_RAW_SPEED)) ||
               (option == static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_RAW_SIGNED_SPEED))
#  if P182_ADVANCED_FEATURES
               || (option == static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_PEAK_SPEED))
               || (option == static_cast<uint8_t>(P182_OutputValue::P182_OUTPUT_PEAK_SIGNED_SPEED))
#  endif // if P182_ADVANCED_FEATURES
              );

            if (measurementChanged || speedUnitChanged) {
              // Clear stale per-slot metadata when the measurement semantics change.
              ExtraTaskSettings.setTaskVarUnitOfMeasure(i, 0);
            }
          }
# endif // if FEATURE_TASKVALUE_UNIT_OF_MEASURE

          P182_data->setRuntimeSettings(
            event,
            static_cast<P182_OperatingMode>(P182_OPERATING_MODE),
            static_cast<P182_SpeedUnit>(P182_SPEED_UNIT),
            static_cast<P182_TargetSelection>(P182_TARGET_SELECTION),
            P182_GET_MIN_TARGET_ANGLE,
            P182_GET_MAX_TARGET_ANGLE,
            P182_GET_GENERATE_EVENTS,
            P182_GET_GEOMETRY_SPEED_CORR,
            P182_GEOMETRY_OFFSET / 10.0f);
# if P182_ADVANCED_FEATURES
          P182_data->setAdvancedSettings(
            P182_GET_VEHICLE_PASS_TIMEOUT,
            P182_GET_MIN_TARGET_DISTANCE,
            P182_GET_MAX_TARGET_DISTANCE);
# endif // if P182_ADVANCED_FEATURES
        }

        if (isFormItemChecked(F("_modify"))) {
          if (!P182_data->radarConfigValid()) {
            addLog(LOG_LEVEL_ERROR, F("P182 : Radar settings not written; current LD2451 configuration is unavailable"));
          } else {
            const uint8_t maxDistance = constrain(getFormItemInt(F("_maxdist")),  10, 100);
            const uint8_t direction   = constrain(getFormItemInt(F("_rdir")),     0,  2);

            const uint8_t minSpeedKph = constrain(getFormItemInt(F("_minspeed")), 0,  120);

            const uint8_t noTargetDelay = constrain(getFormItemInt(F("_delay")),    0,  255);
            const uint8_t triggerCount  = constrain(getFormItemInt(F("_trigger")),  1,  10);
            uint8_t sensitivity         = getFormItemInt(F("_sens"));

            if (!((sensitivity == 0) || ((sensitivity >= 3) && (sensitivity <= 8)))) {
              sensitivity = 0;
            }

            const bool written = P182_data->writeRadarConfiguration(maxDistance,
                                                                    direction,
                                                                    minSpeedKph,
                                                                    noTargetDelay,
                                                                    triggerCount,
                                                                    sensitivity);

            addLog(written ? LOG_LEVEL_INFO : LOG_LEVEL_ERROR,
                   written
                     ? F("P182 : LD2451 radar settings updated and verified")
                     : F("P182 : Failed to update/verify LD2451 radar settings"));
          }
        }
      }

      success = true;
      break;
    }

    case PLUGIN_INIT:
    {
      const int8_t rxPin               = serialHelper_getRxPin(event);
      const int8_t txPin               = serialHelper_getTxPin(event);
      const ESPEasySerialPort portType = serialHelper_getSerialType(event);

      success = initPluginTaskData(event->TaskIndex,
                                   new (std::nothrow) P182_data_struct(portType,
                                                                       rxPin,
                                                                       txPin));

      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

      if ((nullptr != P182_data) && success) {
        {
          const long  offsetTenths = P182_GEOMETRY_OFFSET;
          const float offsetM      = ((offsetTenths >= 0) && (offsetTenths <= 250))
            ? offsetTenths / 10.0f
            : 0.0f;

          P182_data->setRuntimeSettings(
            event,
            static_cast<P182_OperatingMode>(P182_OPERATING_MODE),
            static_cast<P182_SpeedUnit>(P182_SPEED_UNIT),
            static_cast<P182_TargetSelection>(P182_TARGET_SELECTION),
            P182_GET_MIN_TARGET_ANGLE,
            P182_GET_MAX_TARGET_ANGLE,
            P182_GET_GENERATE_EVENTS,
            P182_GET_GEOMETRY_SPEED_CORR,
            offsetM);
# if P182_ADVANCED_FEATURES
          {
            uint16_t passTimeoutMs = P182_GET_VEHICLE_PASS_TIMEOUT;

            if ((passTimeoutMs < P182_data_struct::P182_MIN_PASS_TIMEOUT_MS) ||
                (passTimeoutMs > P182_data_struct::P182_MAX_PASS_TIMEOUT_MS)) {
              passTimeoutMs = P182_data_struct::P182_DEFAULT_PASS_TIMEOUT_MS;
            }
            P182_data->setAdvancedSettings(
              passTimeoutMs,
              P182_GET_MIN_TARGET_DISTANCE,
              P182_GET_MAX_TARGET_DISTANCE);
          }
# endif // if P182_ADVANCED_FEATURES
        }
      }

# if P182_ADVANCED_FEATURES
      P182_data_struct::restoreVehicleSessionState(event->TaskIndex, success ? P182_data : nullptr);
# endif // if P182_ADVANCED_FEATURES

      if ((nullptr != P182_data) && success) {
        success = P182_data->connectSerial();

        if (success) {
          P182_data->refreshRadarConfiguration();
        }
      }

      addLog(LOG_LEVEL_INFO, concat(F("P182 : INIT, success: "), success ? 1 : 0));
      break;
    }

    case PLUGIN_READ:
    {
      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P182_data) {
        success = P182_data->plugin_read(event);
      }
      break;
    }

    case PLUGIN_WRITE:
    {
      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P182_data) {
        success = P182_data->plugin_write(event, string);
      }
      break;
    }

    case PLUGIN_GET_CONFIG_VALUE:
    {
      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P182_data) {
        success = P182_data->plugin_get_config_value(event, string);
      }
      break;
    }

    case PLUGIN_EXIT:
    {
      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P182_data) {
        P182_data->disconnectSerial();
      }

      success = true;
      break;
    }

    case PLUGIN_FIFTY_PER_SECOND:
    {
      P182_data_struct *P182_data = static_cast<P182_data_struct *>(getPluginTaskData(event->TaskIndex));

      if ((nullptr != P182_data) && P182_data->isRunning()) {
        success = P182_data->processSensor(event);
      }
      break;
    }
  }

  return success;
}

#endif // USES_P182
