#ifndef PLUGINSTRUCTS_P098_DATA_STRUCT_H
#define PLUGINSTRUCTS_P098_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"
#ifdef USES_P098

# include <GPIO_Direct_Access.h>

# ifndef P098_FEATURE_STEP_DIR
#  ifdef ESP32
#   define P098_FEATURE_STEP_DIR   1
#  endif
#  ifdef ESP8266
#   define P098_FEATURE_STEP_DIR   0
#  endif
# endif // ifndef P098_FEATURE_STEP_DIR

# if P098_FEATURE_STEP_DIR

// Forward declarations of the SDK timer types, so the SDK headers are only needed in the .cpp
#  ifdef ESP32
struct esp_timer;
#  endif // ifdef ESP32
#  ifdef ESP8266
struct _ETSTIMER_;
#  endif // ifdef ESP8266
# endif // if P098_FEATURE_STEP_DIR


# define P098_LIMIT_SWITCH_TRIGGERPOS_MARGIN 10

struct P098_GPIO_config {

  uint8_t high() const {
    return inverted ? 0 : 1;
  }

  uint8_t low() const {
    return inverted ? 1 : 0;
  }

  // Don't call this from ISR functions.
  bool readState() const {
    return (DIRECT_pinRead_ISR(gpio) != 0) ^ inverted;
  }

  uint64_t timer_us = 100000;
  int      gpio     = -1;
  bool     pullUp   = false;
  bool     inverted = false;

};

struct P098_config_struct {
  // Stored, so do not change values
  enum class PWM_mode_type {
    NoPWM = 0,
    PWM   = 1,
    # if P098_FEATURE_STEP_DIR
    StepDir = 2, // motorFwd = Step signal, motorRev = Direction signal
    # endif // if P098_FEATURE_STEP_DIR

    MAX_TYPE

  };

  static const __FlashStringHelper* toString(P098_config_struct::PWM_mode_type PWM_mode);

  P098_GPIO_config motorFwd;
  P098_GPIO_config motorRev;

  P098_GPIO_config limitA;
  P098_GPIO_config limitB;
  P098_GPIO_config encoder;
  uint32_t         pwm_freq = 1000;

  int gpio_analogIn = -1;

  uint32_t pwm_duty_cycle = 1023;

  PWM_mode_type PWM_mode = PWM_mode_type::NoPWM;

  bool encoder_pu         = false;
  bool pwm_soft_startstop = false;

  uint32_t virtualSpeed   = 0; // steps per ms
  int      pos0supplement = 0; // steps

};

struct P098_limit_switch_state {
  // States:
  // - Low              : triggerpos 0, logic state = low
  // - TriggerWaitBounce: Stored triggerpos is preliminary, logic state = high
  // - TriggerRejected  : logic state = low within bounce timeout
  //                   -> clear triggerpos & clear timestamp
  //                   -> new state: Low
  // - High             : logic state was high for minimal debounce duration
  //                      triggerpos is accepted.
  //                      May also store the position of the limit switch.
  enum class State {
    Low,
    TriggerWaitBounce,
    High

  };

  uint64_t lastChanged_us = 0;
  int      triggerpos     = 0;
  int      switchpos      = 0;
  State    state          = State::Low;
  bool     switchposSet   = false;

};

struct P098_data_struct : public PluginTaskData_base {
  enum class State {
    Idle,
    RunFwd,
    RunRev,
    StopLimitSw,
    StopPosReached,
    StopEncoderTimeout

  };

  P098_data_struct(const P098_config_struct& config);
  P098_data_struct() = delete;
  virtual ~P098_data_struct();

  bool begin(int pos,
             int limitApos,
             int limitBpos);

  // Perform regular loop
  // Return false when state should be checked.
  bool loop();

  bool homePosSet() const;
  bool canRun();

  void findHome();

  // Run the motor N steps forward
  // N <= 0: Move till limit B switch is reached
  void moveForward(int steps);

  // Run the motor N steps in revere
  void moveReverse(int steps);

  // Move to absolute position.
  // May return false if the state was not (yet) cleared or position of limit switch is unknown.
  bool moveToPos(int pos);

  // Stop the motors and set the state to idle.
  void stop();

  int  getPosition() const;

  void getLimitSwitchStates(bool& limitA,
                            bool& limitB) const;

  void getLimitSwitchPositions(int& limitA,
                               int& limitB) const;

  State state       = State::Idle;
  bool  initialized = false;

private:

  const P098_config_struct         _config;
  volatile P098_limit_switch_state limitA;
  volatile P098_limit_switch_state limitB;
  ESPEASY_VOLATILE(int)            position           = 0;
  ESPEASY_VOLATILE(uint64_t)       enc_lastChanged_us = 0;
  uint64_t lastVirtualSpeedApplied_us = 0;
  int      pos_dest                   = 0;
  int      pos_overshoot              = 0;

  # if P098_FEATURE_STEP_DIR

  // Step/Direction mode
  bool              stepping         = false; // Step signal is active
  bool              stepForward      = false;
  bool              stepTimerArmed   = false;
  uint32_t          stepFreq         = 1000;  // Hz
  uint32_t          stepTarget       = 0;     // Nr of steps to make, only valid when stepTimerArmed
  int               stepStartPos     = 0;
  uint64_t          stepStart_us     = 0;     // 0 = position is not computed from elapsed time
  uint64_t          stepDuration_us  = 0;     // Intended duration of the Step signal
  volatile uint64_t stepEnd_us       = 0;     // Actual end of the Step signal, set by the timer
  volatile bool     stepTimerExpired = false;
  #  ifdef ESP32
  esp_timer *stepTimer = nullptr;
  #  endif // ifdef ESP32
  #  ifdef ESP8266
  _ETSTIMER_ *stepTimer = nullptr;
  #  endif // ifdef ESP8266

  bool isStepDir() const {
    return _config.PWM_mode == P098_config_struct::PWM_mode_type::StepDir;
  }

  # endif // if P098_FEATURE_STEP_DIR

  void startMoving();
  void updatePosition();

  void checkLimit(volatile P098_limit_switch_state& switch_state);
  void checkPosition();

  // Remaining distance to pos_dest in the given direction, <= 0 when reached.
  // 64 bit as pos_dest can be INT_MIN or INT_MAX
  int64_t getRemaining(bool forward) const;

  void    setPinState(const P098_GPIO_config& gpio_config,
                      int8_t                  state);

  # if P098_FEATURE_STEP_DIR

  // Step/Direction mode: Start/stop generating the Step signal
  void startStepping(bool forward);
  void stopStepping();

  // Arm the timer to end the Step signal after stepTarget steps
  void armStepTimer();
  void disarmStepTimer();

  // Disconnect the Step signal from the pin and set the pin to its idle level.
  void cutStepSignal();

  // Compute the position based on the step frequency and the elapsed time.
  // Only used when no encoder is present
  void        updateStepPosition();
  int         getStepPositionAt(uint64_t time_us) const;

  static void stepTimerCallback(void *arg);
  # else // if P098_FEATURE_STEP_DIR

  void        updateStepPosition() {}

  # endif // if P098_FEATURE_STEP_DIR

  static bool setPinMode(const P098_GPIO_config& gpio_config);

  static void check_limit_switch(
    const P098_GPIO_config          & gpio_config,
    volatile P098_limit_switch_state& switch_state);

  static void mark_limit_switch_state(
    int                               triggerpos,
    volatile P098_limit_switch_state& switch_state);

  bool        check_encoder_timeout(const P098_GPIO_config& gpio_config);

  static void process_limit_switch(
    const P098_GPIO_config          & gpio_config,
    volatile P098_limit_switch_state& switch_state,
    int                               position);

  static void ISRlimitA(P098_data_struct *self);
  static void ISRlimitB(P098_data_struct *self);
  static void ISRencoder(P098_data_struct *self);

};

#endif // ifdef USES_P098
#endif // ifndef PLUGINSTRUCTS_P098_DATA_STRUCT_H
