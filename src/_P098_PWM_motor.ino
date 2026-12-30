#include "_Plugin_Helper.h"
#ifdef USES_P098

// #######################################################################################################
// ########################################## Plugin 098 PWM Motor  ######################################
// #######################################################################################################

/** Changelog:
 * 2026-12-29 tonhuisman: Add Motor Control option Step/Direction, for stepper drivers like TMC2209 and DRV8825
 *                        Fix: Configured PWM Frequency was not used, always using 1000 Hz
 * 2025-01-12 tonhuisman: Add support for MQTT AutoDiscovery (not supported PWM Motor)
 *                        Correct plugin banner (line 5)
 */

# include "src/PluginStructs/P098_data_struct.h"

# define PLUGIN_098
# define PLUGIN_ID_098         98
# define PLUGIN_NAME_098       "Motor - PWM Motor"
# define PLUGIN_VALUENAME1_098 "Position"
# define PLUGIN_VALUENAME2_098 "LimitA"
# define PLUGIN_VALUENAME3_098 "LimitB"
# define PLUGIN_VALUENAME4_098 "LimitApos"


# define P098_PWM_FREQ       PCONFIG_LONG(0)
# define P098_FLAGS          PCONFIG_LONG(1)
# define P098_LIMIT_SWA_GPIO PCONFIG(0)
# define P098_LIMIT_SWB_GPIO PCONFIG(1)
# define P098_MOTOR_CONTROL  PCONFIG(2)
# ifdef ESP32
#  define P098_ANALOG_GPIO    PCONFIG(3)
# endif // ifdef ESP32
# define P098_LIMIT_SWA_DEBOUNCE PCONFIG(4)
# define P098_LIMIT_SWB_DEBOUNCE PCONFIG(5)
# define P098_ENC_TIMEOUT        PCONFIG(6)
# define P098_PWM_DUTY           PCONFIG(7)
# define P098_VIRTUAL_SPEED      PCONFIG_LONG(2)
# define P098_POS_0_SUPPLEMENT   PCONFIG_LONG(3)


# define P098_FLAGBIT_LIM_A_PULLUP         0
# define P098_FLAGBIT_LIM_B_PULLUP         1
# define P098_FLAGBIT_ENC_IN_PULLUP        2
# define P098_FLAGBIT_LIM_A_INVERTED       3
# define P098_FLAGBIT_LIM_B_INVERTED       4
# define P098_FLAGBIT_MOTOR_FWD_INVERTED   5
# define P098_FLAGBIT_MOTOR_REV_INVERTED   6
# define P098_FLAGBIT_PWM_SOFT_STARTSTOP   7


boolean Plugin_098(uint8_t function, struct EventStruct *event, String& string)
{
  boolean success = false;

  switch (function)
  {
    case PLUGIN_DEVICE_ADD:
    {
      auto& dev = Device[++deviceCount];
      dev.Number         = PLUGIN_ID_098;
      dev.Type           = DEVICE_TYPE_CUSTOM0;
      dev.VType          = Sensor_VType::SENSOR_TYPE_QUAD;
      dev.ValueCount     = 4;
      dev.SendDataOption = true;
      dev.TimerOption    = true;
      dev.TimerOptional  = true;
      break;
    }

    case PLUGIN_GET_DEVICENAME:
    {
      string = F(PLUGIN_NAME_098);
      break;
    }

    case PLUGIN_GET_DEVICEVALUENAMES:
    {
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[0], PSTR(PLUGIN_VALUENAME1_098));
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[1], PSTR(PLUGIN_VALUENAME2_098));
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[2], PSTR(PLUGIN_VALUENAME3_098));
      strcpy_P(ExtraTaskSettings.TaskDeviceValueNames[3], PSTR(PLUGIN_VALUENAME4_098));
      break;
    }

    # if FEATURE_MQTT_DISCOVER
    case PLUGIN_GET_DISCOVERY_VTYPES:
    {
      event->Par1 = static_cast<int>(Sensor_VType::SENSOR_TYPE_NONE); // Not yet supported
      success     = true;
      break;
    }
    # endif // if FEATURE_MQTT_DISCOVER

    case PLUGIN_WEBFORM_SHOW_GPIO_DESCR:
    {
      const __FlashStringHelper *labels[] = {
        # if P098_FEATURE_STEP_DIR
        F("M Fwd/Stp"),
        F("M Rev/Dir"),
        # else // if P098_FEATURE_STEP_DIR
        F("M Fwd"),
        F("M Rev"),
        # endif // if P098_FEATURE_STEP_DIR
        F("Enc"),
        # ifdef ESP32
        #if SOC_ADC_SUPPORTED
        F("Analog"),
        #endif
        # endif // ifdef ESP32
        F("Lim A"),
        F("Lim B")
      };
      const int values[] = {
        CONFIG_PIN1,
        CONFIG_PIN2,
        CONFIG_PIN3,
        # ifdef ESP32
        #if SOC_ADC_SUPPORTED
        P098_ANALOG_GPIO,
        #endif
        # endif // ifdef ESP32
        P098_LIMIT_SWA_GPIO,
        P098_LIMIT_SWB_GPIO
      };
      constexpr size_t nrElements = NR_ELEMENTS(values);

      for (size_t i = 0; i < nrElements; ++i) {
        if (i != 0) { addHtml(event->String1); }
        addHtml(labels[i]);
        addHtml(F(":&nbsp;"));
        addHtml(formatGpioLabel(values[i], true));
      }

      success = true;
      break;
    }

    /*
        case PLUGIN_WEBFORM_SHOW_VALUES:
        {
          P098_data_struct *P098_data =
            static_cast<P098_data_struct *>(getPluginTaskData(event->TaskIndex));

          if (nullptr != P098_data) {
            byte varNr = VARS_PER_TASK;
            int limitApos, limitBpos;
            P098_data->getLimitSwitchPositions(limitApos, limitBpos);

            TaskValuesWriterHelper data(event);
            data.writeCustom(varNr++, F("LimitBpos"), String(limitBpos));
            data.writeCustom(varNr++, F("State"),  String(static_cast<int>(P098_data->state)), true);

            // success = true;
          }
          break;
        }
     */
    case PLUGIN_SET_DEFAULTS:
    {
      P098_FLAGS              = 0;
      P098_LIMIT_SWA_GPIO     = -1;
      P098_LIMIT_SWB_GPIO     = -1;
      P098_LIMIT_SWA_DEBOUNCE = 100;
      P098_LIMIT_SWB_DEBOUNCE = 100;
      P098_ENC_TIMEOUT        = 100;
      P098_VIRTUAL_SPEED      = 0;
      P098_POS_0_SUPPLEMENT   = 0;
      P098_MOTOR_CONTROL      = 0; // No PWM
      P098_PWM_FREQ           = 1000;
      P098_PWM_DUTY           = 1023;
      # ifdef ESP32
      #if SOC_ADC_SUPPORTED
      P098_ANALOG_GPIO = -1; // Analog feedback
      #endif
      # endif // ifdef ESP32

      break;
    }

    case PLUGIN_WEBFORM_LOAD:
    {
      addFormSubHeader(F("Motor Control"));

      // We load/save the TaskDevicePin ourselves to allow to combine the pin specific configuration be shown along with the pin selection.
      addFormPinSelect(PinSelectPurpose::Generic_output,
                       # if P098_FEATURE_STEP_DIR
                       formatGpioName_output(F("Motor Fwd / Step")),
                       # else // if P098_FEATURE_STEP_DIR
                       formatGpioName_output(F("Motor Fwd")),
                       # endif // if P098_FEATURE_STEP_DIR
                       F("taskdevicepin1"),
                       CONFIG_PIN1);
      addFormCheckBox(F("Motor Fwd Inverted"), F("fwd_inv"), bitRead(P098_FLAGS, P098_FLAGBIT_MOTOR_FWD_INVERTED));

      addFormSeparator(2);

      addFormPinSelect(PinSelectPurpose::Generic_output,
                       # if P098_FEATURE_STEP_DIR
                       formatGpioName_output(F("Motor Rev / Direction")),
                       # else // if P098_FEATURE_STEP_DIR
                       formatGpioName_output(F("Motor Rev")),
                       # endif // if P098_FEATURE_STEP_DIR
                       F("taskdevicepin2"),
                       CONFIG_PIN2);
      addFormCheckBox(F("Motor Rev Inverted"), F("rev_inv"), bitRead(P098_FLAGS, P098_FLAGBIT_MOTOR_REV_INVERTED));

      addFormSeparator(2);

      {
        # define P098_PWM_MODE_TYPES  static_cast<int>(P098_config_struct::PWM_mode_type::MAX_TYPE)
        const __FlashStringHelper *options[P098_PWM_MODE_TYPES];
        int optionValues[P098_PWM_MODE_TYPES];

        for (int i = 0; i < P098_PWM_MODE_TYPES; ++i) {
          options[i]      = P098_config_struct::toString(static_cast<P098_config_struct::PWM_mode_type>(i));
          optionValues[i] = i;
        }
        const FormSelectorOptions selector(P098_PWM_MODE_TYPES, options, optionValues);
        selector.addFormSelector(F("Motor Control"), F("motor_contr"), P098_MOTOR_CONTROL);
        # if P098_FEATURE_STEP_DIR
        addFormNote(F("Step/Direction: PWM Frequency sets the steps/sec. Duty Cycle, Soft Start/Stop and Virtual speed are not used."));
        # endif // if P098_FEATURE_STEP_DIR
      }
      addFormNumericBox(F("PWM Frequency"), F("pwm_freq"), P098_PWM_FREQ, 50, 100000);
      addUnit(F("Hz"));
      addFormNumericBox(F("PWM Duty Cycle"), F("pwm_duty"), P098_PWM_DUTY, 0, 1023);
      addFormCheckBox(F("PWM Soft Start/Stop"), F("pwm_soft_st"), bitRead(P098_FLAGS, P098_FLAGBIT_PWM_SOFT_STARTSTOP));


      addFormSubHeader(F("Feedback"));

      addFormPinSelect(PinSelectPurpose::Generic_input,
                       formatGpioName_input_optional(F("Encoder")),
                       F("taskdevicepin3"),
                       CONFIG_PIN3);
      addFormCheckBox(F("Encoder Pull-Up"), F("enc_pu"), bitRead(P098_FLAGS, P098_FLAGBIT_ENC_IN_PULLUP));
      addFormNumericBox(F("Encoder Timeout"), F("enc_timeout"), P098_ENC_TIMEOUT, 0, 1000);
      addUnit(F("ms"));

      addFormNumericBox(F("Virtual speed"), F("virtual_speed"), P098_VIRTUAL_SPEED, 0, 2147483647);
      addUnit(F("steps/ms"));

      addFormNumericBox(F("Position 0 Supplement"), F("pos0_supplement"), P098_POS_0_SUPPLEMENT, -2147483648, 2147483647);
      addUnit(F("steps"));


# ifdef ESP32
#if SOC_ADC_SUPPORTED
      addRowLabel(formatGpioName_input_optional(F("Analog Feedback")));
      addADC_PinSelect(AdcPinSelectPurpose::ADC_Touch_Optional, F("analogpin"), P098_ANALOG_GPIO);
#endif
# endif // ifdef ESP32

      addFormSubHeader(F("Limit Switches"));

      addFormPinSelect(PinSelectPurpose::Generic_input,
                       formatGpioName_input_optional(F("Limit A")),
                       F("limit_a"),
                       P098_LIMIT_SWA_GPIO);
      addFormCheckBox(F("Limit A Pull-Up"),  F("limit_a_pu"),  bitRead(P098_FLAGS, P098_FLAGBIT_LIM_A_PULLUP));
      addFormCheckBox(F("Limit A Inverted"), F("limit_a_inv"), bitRead(P098_FLAGS, P098_FLAGBIT_LIM_A_INVERTED));
      addFormNumericBox(F("Limit A Debounce"), F("limit_a_debounce"), P098_LIMIT_SWA_DEBOUNCE, 0, 1000);
      addUnit(F("ms"));

      addFormSeparator(2);

      addFormPinSelect(PinSelectPurpose::Generic_input,
                       formatGpioName_input_optional(F("Limit B")),
                       F("limit_b"),
                       P098_LIMIT_SWB_GPIO);
      addFormCheckBox(F("Limit B Pull-Up"),  F("limit_b_pu"),  bitRead(P098_FLAGS, P098_FLAGBIT_LIM_B_PULLUP));
      addFormCheckBox(F("Limit B Inverted"), F("limit_b_inv"), bitRead(P098_FLAGS, P098_FLAGBIT_LIM_B_INVERTED));
      addFormNumericBox(F("Limit B Debounce"), F("limit_b_debounce"), P098_LIMIT_SWB_DEBOUNCE, 0, 1000);
      addUnit(F("ms"));


      success = true;
      break;
    }

    case PLUGIN_WEBFORM_SAVE:
    {
      // We load/save the TaskDevicePin ourselves to allow to combine the pin specific configuration be shown along with the pin selection.
      CONFIG_PIN1 = getFormItemInt(F("taskdevicepin1"));
      CONFIG_PIN2 = getFormItemInt(F("taskdevicepin2"));
      CONFIG_PIN3 = getFormItemInt(F("taskdevicepin3"));

      P098_ENC_TIMEOUT      = getFormItemInt(F("enc_timeout"));
      P098_VIRTUAL_SPEED    = getFormItemInt(F("virtual_speed"));
      P098_POS_0_SUPPLEMENT = getFormItemInt(F("pos0_supplement"));

      P098_LIMIT_SWA_GPIO     = getFormItemInt(F("limit_a"));
      P098_LIMIT_SWB_GPIO     = getFormItemInt(F("limit_b"));
      P098_LIMIT_SWA_DEBOUNCE = getFormItemInt(F("limit_a_debounce"));
      P098_LIMIT_SWB_DEBOUNCE = getFormItemInt(F("limit_b_debounce"));

      P098_MOTOR_CONTROL = getFormItemInt(F("motor_contr"));
      P098_PWM_FREQ      = getFormItemInt(F("pwm_freq"));
      P098_PWM_DUTY      = getFormItemInt(F("pwm_duty"));
      # ifdef ESP32
      #if SOC_ADC_SUPPORTED
      P098_ANALOG_GPIO = getFormItemInt(F("analogpin"));
      #endif
      # endif // ifdef ESP32

      P098_FLAGS = 0;

      if (isFormItemChecked(F("fwd_inv"))) { bitSet(P098_FLAGS, P098_FLAGBIT_MOTOR_FWD_INVERTED); }

      if (isFormItemChecked(F("rev_inv"))) { bitSet(P098_FLAGS, P098_FLAGBIT_MOTOR_REV_INVERTED); }

      if (isFormItemChecked(F("pwm_soft_st"))) { bitSet(P098_FLAGS, P098_FLAGBIT_PWM_SOFT_STARTSTOP); }

      if (isFormItemChecked(F("enc_pu"))) { bitSet(P098_FLAGS, P098_FLAGBIT_ENC_IN_PULLUP); }

      if (isFormItemChecked(F("limit_a_pu"))) { bitSet(P098_FLAGS, P098_FLAGBIT_LIM_A_PULLUP); }

      if (isFormItemChecked(F("limit_b_pu"))) { bitSet(P098_FLAGS, P098_FLAGBIT_LIM_B_PULLUP); }

      if (isFormItemChecked(F("limit_a_inv"))) { bitSet(P098_FLAGS, P098_FLAGBIT_LIM_A_INVERTED); }

      if (isFormItemChecked(F("limit_b_inv"))) { bitSet(P098_FLAGS, P098_FLAGBIT_LIM_B_INVERTED); }

      success = true;
      break;
    }

    case PLUGIN_INIT:
    {
      P098_config_struct config;
      config.motorFwd.gpio    = CONFIG_PIN1;
      config.motorRev.gpio    = CONFIG_PIN2;
      config.encoder.gpio     = CONFIG_PIN3;
      config.encoder.timer_us = P098_ENC_TIMEOUT * 1000;
      config.virtualSpeed     = P098_VIRTUAL_SPEED;
      config.pos0supplement   = P098_POS_0_SUPPLEMENT;
      config.limitA.gpio      = P098_LIMIT_SWA_GPIO;
      config.limitB.gpio      = P098_LIMIT_SWB_GPIO;
      config.limitA.timer_us  = P098_LIMIT_SWA_DEBOUNCE * 1000;
      config.limitB.timer_us  = P098_LIMIT_SWB_DEBOUNCE * 1000;
      # ifdef ESP32
      #if SOC_ADC_SUPPORTED
      config.gpio_analogIn = P098_ANALOG_GPIO;
      #endif
      # endif // ifdef ESP32
      config.motorFwd.inverted = bitRead(P098_FLAGS, P098_FLAGBIT_MOTOR_FWD_INVERTED);
      config.motorRev.inverted = bitRead(P098_FLAGS, P098_FLAGBIT_MOTOR_REV_INVERTED);
      config.limitA.inverted   = bitRead(P098_FLAGS, P098_FLAGBIT_LIM_A_INVERTED);
      config.limitB.inverted   = bitRead(P098_FLAGS, P098_FLAGBIT_LIM_B_INVERTED);
      config.limitA.pullUp     = bitRead(P098_FLAGS, P098_FLAGBIT_LIM_A_PULLUP);
      config.limitB.pullUp     = bitRead(P098_FLAGS, P098_FLAGBIT_LIM_B_PULLUP);
      config.encoder.pullUp    = bitRead(P098_FLAGS, P098_FLAGBIT_ENC_IN_PULLUP);

      config.PWM_mode           = static_cast<P098_config_struct::PWM_mode_type>(P098_MOTOR_CONTROL);
      config.pwm_soft_startstop = bitRead(P098_FLAGS, P098_FLAGBIT_PWM_SOFT_STARTSTOP);
      config.pwm_duty_cycle     = P098_PWM_DUTY;
      config.pwm_freq           = P098_PWM_FREQ;

      initPluginTaskData(event->TaskIndex, new (std::nothrow) P098_data_struct(config));
      P098_data_struct *P098_data =
        static_cast<P098_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P098_data) {
        // Restore the last known values on warm boot.
        P098_data->begin(
          UserVar[event->BaseVarIndex + 0], // Position
          UserVar[event->BaseVarIndex + 3], // limitApos
          0);                               // limitBpos is not stored in RTC
        success = true;
      }
      break;
    }

    case PLUGIN_FIFTY_PER_SECOND:
    {
      P098_data_struct *P098_data =
        static_cast<P098_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P098_data) {
        bool limitA_triggered, limitB_triggered = false;
        P098_data->getLimitSwitchStates(limitA_triggered, limitB_triggered);

        P098_data->loop();

        switch (P098_data->state) {
          case P098_data_struct::State::Idle:
          case P098_data_struct::State::RunFwd:
          case P098_data_struct::State::RunRev:
            break;
          case P098_data_struct::State::StopLimitSw:
          case P098_data_struct::State::StopPosReached:
          case P098_data_struct::State::StopEncoderTimeout:
          {
            if (Settings.UseRules) {
              String RuleEvent = getTaskDeviceName(event->TaskIndex);
              RuleEvent += '#';

              if (limitA_triggered) {
                eventQueue.addMove(concat(RuleEvent, F("limitA")));
              }

              if (limitB_triggered) {
                eventQueue.addMove(concat(RuleEvent, F("limitB")));
              }

              if (P098_data->state == P098_data_struct::State::StopPosReached) {
                eventQueue.addMove(concat(RuleEvent, F("positionReached")));
              }

              if (P098_data->state == P098_data_struct::State::StopEncoderTimeout) {
                eventQueue.addMove(concat(RuleEvent, F("encoderTimeout")));
              }
            }
            P098_data->state = P098_data_struct::State::Idle;
            break;
          }
        }

        // }
        int limitApos, limitBpos;
        P098_data->getLimitSwitchPositions(limitApos, limitBpos);
        UserVar.setFloat(event->TaskIndex, 0, P098_data->getPosition());
        UserVar.setFloat(event->TaskIndex, 1, limitA_triggered ? 1 : 0);
        UserVar.setFloat(event->TaskIndex, 2, limitB_triggered ? 1 : 0);
        UserVar.setFloat(event->TaskIndex, 3, limitApos);

        success = true;
      }
      break;
    }

    case PLUGIN_READ:
    {
      P098_data_struct *P098_data =
        static_cast<P098_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P098_data) {
        bool limitA_triggered, limitB_triggered = false;
        P098_data->getLimitSwitchStates(limitA_triggered, limitB_triggered);

        int limitApos, limitBpos;
        P098_data->getLimitSwitchPositions(limitApos, limitBpos);

        UserVar.setFloat(event->TaskIndex, 0, P098_data->getPosition());
        UserVar.setFloat(event->TaskIndex, 1, limitA_triggered ? 1 : 0);
        UserVar.setFloat(event->TaskIndex, 2, limitB_triggered ? 1 : 0);
        UserVar.setFloat(event->TaskIndex, 3, limitApos);

        success = true;
      }
      break;
    }

    case PLUGIN_WRITE:
    {
      P098_data_struct *P098_data =
        static_cast<P098_data_struct *>(getPluginTaskData(event->TaskIndex));

      if (nullptr != P098_data) {
        const String command = parseString(string, 1);

        if (command.startsWith(F("pwmmotor"))) {
          if (equals(command, F("pwmmotorhome"))) {
            // Run the motor in reverse till limit A switch is reached
            P098_data->findHome();
            success = true;
          } else if (equals(command, F("pwmmotorend"))) {
            // Run the motor forward till limit B switch is reached
            P098_data->moveForward(-1);
            success = true;
          } else if (equals(command, F("pwmmotorforward"))) {
            // Run the motor N steps forward
            // N <= 0: Move till limit B switch is reached
            P098_data->moveForward(event->Par1);
            success = true;
          } else if (equals(command, F("pwmmotorreverse"))) {
            // Run the motor N steps in reverse
            P098_data->moveReverse(event->Par1);
            success = true;
          } else if (equals(command, F("pwmmotorstop"))) {
            // Run the motor N steps in reverse
            P098_data->stop();
            success = true;
          } else if (equals(command, F("pwmmotormovetopos"))) {
            // Run the motor in the required direction to position N
            // What to do when position is unknown?
            if (!P098_data->moveToPos(event->Par1)) {
              if (!P098_data->homePosSet()) {
                addLog(LOG_LEVEL_ERROR, F("PWM motor: Home position unknown"));
              } else {
                addLog(LOG_LEVEL_ERROR, F("PWM motor: Cannot move to position"));
              }
            }
            success = true;
          }
        }
      }

      break;
    }
  }
  return success;
}

#endif // USES_P098
