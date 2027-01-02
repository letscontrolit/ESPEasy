#include "../PluginStructs/P098_data_struct.h"

#ifdef USES_P098

# include "../ESPEasyCore/ESPEasyGPIO.h"

# if P098_FEATURE_STEP_DIR
# ifdef ESP32
#  include <driver/gpio.h>
#  include <esp_rom_gpio.h>
#  include <esp_timer.h>
#  include <soc/gpio_sig_map.h>
# endif // ifdef ESP32
# ifdef ESP8266
#  include <os_type.h> // os_timer_t
#  include <osapi.h>   // os_timer_setfn, os_timer_arm, os_timer_disarm
# endif // ifdef ESP8266
# endif // if P098_FEATURE_STEP_DIR

# include "../Commands/GPIO.h" // FIXME TD-er: Only needed till we can call GPIO commands from the ESPEasy core.


const __FlashStringHelper * P098_config_struct::toString(P098_config_struct::PWM_mode_type PWM_mode) {
  switch (PWM_mode) {
    case P098_config_struct::PWM_mode_type::NoPWM:  return F("No PWM");
    case P098_config_struct::PWM_mode_type::PWM:    return F("PWM");
    # if P098_FEATURE_STEP_DIR
    case P098_config_struct::PWM_mode_type::StepDir: return F("Step/Direction");
    # endif // if P098_FEATURE_STEP_DIR

    case P098_config_struct::PWM_mode_type::MAX_TYPE: break;
  }

  return F("");
}

P098_data_struct::P098_data_struct(const P098_config_struct& config) : _config(config) {}

P098_data_struct::~P098_data_struct() {
  if (initialized) {
    // The limit switches, encoder and step timer will no longer be handled, so don't leave the motor running.
    stop();

    # if P098_FEATURE_STEP_DIR
    if (isStepDir()) {
      # ifdef ESP32

      if (stepTimer != nullptr) {
        esp_timer_delete(stepTimer);
        stepTimer = nullptr;
      }
      # endif // ifdef ESP32
      # ifdef ESP8266
      delete stepTimer; // Already disarmed by stop()
      stepTimer = nullptr;
      # endif // ifdef ESP8266
    }
    # endif // if P098_FEATURE_STEP_DIR

    // Optional pins can be set to 'None', only detach from the pins that were attached in begin()
    for (const int gpio : { _config.limitA.gpio, _config.limitB.gpio, _config.encoder.gpio }) {
      if (checkValidPortRange(PLUGIN_GPIO, gpio)) {
        detachInterrupt(digitalPinToInterrupt(gpio));
      }
    }
  }
}

bool P098_data_struct::begin(int pos, int limitApos, int limitBpos)
{
  if (!initialized) {
    initialized = true;

    const bool switchPosSet = pos != 0 && limitApos != 0;

    limitA.switchposSet = switchPosSet;
    limitA.switchpos    = switchPosSet ? limitApos : 0;
    limitB.switchpos    = limitBpos;
    position            = pos + limitA.switchpos;
    stop();
    state = P098_data_struct::State::Idle;

    # if P098_FEATURE_STEP_DIR
    if (isStepDir()) {
      setPinState(_config.motorRev, 0); // Make sure the Direction pin is an output with a defined level
      # ifdef ESP32
      const esp_timer_create_args_t timerArgs = {
        .callback              = &P098_data_struct::stepTimerCallback,
        .arg                   = this,
        .dispatch_method       = ESP_TIMER_TASK,
        .name                  = "P098step",
        .skip_unhandled_events = false
      };

      if (esp_timer_create(&timerArgs, &stepTimer) != ESP_OK) {
        // Will still stop at the requested position, but less accurate as it is then only checked in loop()
        stepTimer = nullptr;
        addLog(LOG_LEVEL_ERROR, F("PWM motor: Cannot create step timer"));
      }
      # endif // ifdef ESP32
      # ifdef ESP8266
      stepTimer = new (std::nothrow) os_timer_t{};

      if (stepTimer != nullptr) {
        os_timer_disarm(stepTimer);
        os_timer_setfn(stepTimer, stepTimerCallback, this);
      }
      # endif // ifdef ESP8266
    }
    # endif // if P098_FEATURE_STEP_DIR

    if (setPinMode(_config.limitA)) {
      attachInterruptArg(
        digitalPinToInterrupt(_config.limitA.gpio),
        reinterpret_cast<void (*)(void *)>(ISRlimitA),
        this, CHANGE);
    }

    if (setPinMode(_config.limitB)) {
      attachInterruptArg(
        digitalPinToInterrupt(_config.limitB.gpio),
        reinterpret_cast<void (*)(void *)>(ISRlimitB),
        this, CHANGE);
    }

    if (setPinMode(_config.encoder)) {
      attachInterruptArg(
        digitalPinToInterrupt(_config.encoder.gpio),
        reinterpret_cast<void (*)(void *)>(ISRencoder),
        this, CHANGE); // Act on 'CHANGE', not on rising/falling
    }
  }

  return true;
}

bool P098_data_struct::loop()
{
  const State old_state(state);

  // Must be done before checking the limit switches, as this also corrects their trigger position.
  updateStepPosition();

  check_limit_switch(_config.limitA, limitA);
  check_limit_switch(_config.limitB, limitB);

  if (check_encoder_timeout(_config.encoder)) {
    stop();
    state = P098_data_struct::State::StopEncoderTimeout;  
    return old_state == state;
  }

  switch (state) {
    case P098_data_struct::State::Idle:
      return true;
    case P098_data_struct::State::RunFwd:
    {
      updatePosition();
      checkLimit(limitB);
      break;
    }
    case P098_data_struct::State::RunRev:
    {
      updatePosition();
      checkLimit(limitA);
      break;
    }
    case P098_data_struct::State::StopEncoderTimeout:
    case P098_data_struct::State::StopLimitSw:
    case P098_data_struct::State::StopPosReached:
      // Still in a state that needs inspection
      return false;
  }

  // Must check when state has changed from running to some other state
  return old_state == state;
}

bool P098_data_struct::homePosSet() const
{
  return limitA.switchposSet;
}

bool P098_data_struct::canRun()
{
  if (checkValidPortRange(PLUGIN_GPIO, _config.limitA.gpio) && !homePosSet()) { return false; }

  switch (state) {
    case P098_data_struct::State::Idle:
    case P098_data_struct::State::RunFwd:
    case P098_data_struct::State::RunRev:
      return true;
    case P098_data_struct::State::StopLimitSw:
    case P098_data_struct::State::StopPosReached:
    case P098_data_struct::State::StopEncoderTimeout:
      // Still in a state that needs inspection
      return false;
  }
  return false;
}

void P098_data_struct::findHome()
{
  pos_dest            = INT_MIN;
  limitA.switchposSet = false;
  startMoving();
}

void P098_data_struct::moveForward(int steps)
{
  updateStepPosition();

  if (steps <= 0) {
    pos_dest            = INT_MAX;
    limitB.switchposSet = false;
  } else {
    pos_dest = position + steps;
  }
  startMoving();
}

void P098_data_struct::moveReverse(int steps)
{
  if (steps > 0) {
    updateStepPosition();
    pos_dest = position - steps;
    startMoving();
  }
}

bool P098_data_struct::moveToPos(int pos)
{
  if (!canRun()) { return false; }
  updateStepPosition();
  const int offset = pos - getPosition();

  pos_dest = position + offset;
  startMoving();
  return true;
}

void P098_data_struct::stop()
{
  # if P098_FEATURE_STEP_DIR

  if (isStepDir()) {
    // Leave the Direction pin as is
    stopStepping();
  } else
  # endif // if P098_FEATURE_STEP_DIR
  {
    setPinState(_config.motorFwd, 0);
    setPinState(_config.motorRev, 0);
  }

  lastVirtualSpeedApplied_us = 0;
}

int P098_data_struct::getPosition() const
{
  if (limitA.switchposSet) {
    return position - limitA.switchpos;
  }
  return position;
}

void P098_data_struct::getLimitSwitchStates(bool& limitA_triggered, bool& limitB_triggered) const
{
  limitA_triggered = limitA.state == P098_limit_switch_state::State::High ? 1 : 0;
  limitB_triggered = limitB.state == P098_limit_switch_state::State::High ? 1 : 0;

  /*
     limitA_triggered = _config.limitA.readState();
     limitB_triggered = _config.limitB.readState();
   */
}

void P098_data_struct::getLimitSwitchPositions(int& limitApos, int& limitBpos) const
{
  limitApos = limitA.switchposSet ? limitA.switchpos : 0;
  limitBpos = limitB.switchposSet ? limitB.switchpos : 0;
}

void P098_data_struct::startMoving()
{
  if(pos_dest == 0) {
    pos_overshoot = -_config.pos0supplement;
  }

  // Stop first, to make sure both outputs will not be set high
  stop();

  const bool forward = pos_dest > position;

  state = forward ? P098_data_struct::State::RunFwd : P098_data_struct::State::RunRev;

  # if P098_FEATURE_STEP_DIR

  if (isStepDir()) {
    startStepping(forward);
  } else
  # endif // if P098_FEATURE_STEP_DIR
  {
    setPinState(forward ? _config.motorFwd : _config.motorRev, 1);
  }
  // Touch the timer, so it will not immediately timeout.
  enc_lastChanged_us = getMicros64();

  if((_config.virtualSpeed > 0)
     # if P098_FEATURE_STEP_DIR
     && !isStepDir()
     # endif // if P098_FEATURE_STEP_DIR
     ) {
    lastVirtualSpeedApplied_us = enc_lastChanged_us;
  }
}

void P098_data_struct::updatePosition()
{
  if(lastVirtualSpeedApplied_us == 0) {
    return; 
  }

  int direction = 0;
  switch (state) {
    case P098_data_struct::State::RunFwd:
    {
      direction = 1;
      break;
    }
    case P098_data_struct::State::RunRev:
    {
      direction = -1;
      break;
    }
    default:
      return;
  }

  uint64_t time = getMicros64();

  // Must be signed, as direction can be negative
  const int64_t steps = static_cast<int64_t>(((time-lastVirtualSpeedApplied_us)*((uint64_t)_config.virtualSpeed))/1000ul);
  if(_config.PWM_mode == P098_config_struct::PWM_mode_type::NoPWM) {
    position += direction*steps;
  } else {
    position += direction*steps*_config.pwm_duty_cycle/1023; // pwm range is 1023
  }
  
  lastVirtualSpeedApplied_us = time;
}

void P098_data_struct::checkLimit(volatile P098_limit_switch_state& switch_state)
{
  if (switch_state.state == P098_limit_switch_state::State::High) {
    stop();
    state = P098_data_struct::State::StopLimitSw;
    return;
  }
  checkPosition();
}

int64_t P098_data_struct::getRemaining(bool forward) const
{
  const int64_t diff = static_cast<int64_t>(pos_dest) - position;

  return (forward ? diff : -diff) - pos_overshoot;
}

void P098_data_struct::checkPosition()
{
  bool mustStop = false;

  switch (state) {
    case P098_data_struct::State::RunFwd:
    case P098_data_struct::State::RunRev:

      mustStop = getRemaining(state == P098_data_struct::State::RunFwd) <= 0;
      break;
    default:
      return;
  }

  # if P098_FEATURE_STEP_DIR
  if (stepTimerExpired) {
    // All requested steps have been made
    mustStop = true;
  }
  # endif // if P098_FEATURE_STEP_DIR

  if (mustStop) {
    stop();
    position -= pos_overshoot;
    pos_overshoot = 0;
    state = P098_data_struct::State::StopPosReached;

    /*
       // Correct for position error
       if (std::abs(position - pos_dest) > 10) {
       startMoving();
       }
     */
  }
}

void P098_data_struct::setPinState(const P098_GPIO_config& gpio_config, int8_t state)
{
  // FIXME TD-er: Must move this code to the ESPEasy core code.
  uint8_t mode = PIN_MODE_OUTPUT;

  state = state == 0 ? gpio_config.low() : gpio_config.high();
  uint32_t key = createKey(PLUGIN_GPIO, gpio_config.gpio);

  if (globalMapPortStatus[key].mode != PIN_MODE_OFFLINE)
  {
    int8_t currentState;
    GPIO_Read(PLUGIN_GPIO, gpio_config.gpio, currentState);

    if (currentState == -1) {
      mode  = PIN_MODE_OFFLINE;
      state = -1;
    }

    switch (_config.PWM_mode) {
      case P098_config_struct::PWM_mode_type::NoPWM:
      # if P098_FEATURE_STEP_DIR
      case P098_config_struct::PWM_mode_type::StepDir: // Direction level or idle level of Step, see startStepping()
      # endif // if P098_FEATURE_STEP_DIR
        if (mode == PIN_MODE_OUTPUT)  {
          createAndSetPortStatus_Mode_State(key, mode, state);
          GPIO_Write(
            PLUGIN_GPIO,
            gpio_config.gpio,
            state,
            mode);
        }
        break;
      case P098_config_struct::PWM_mode_type::PWM:
      {
        const uint32_t dutycycle = state == 0 ? 0 : _config.pwm_duty_cycle;
        const uint32_t fade_duration = _config.pwm_soft_startstop ? 
              100 /* (_config.encoder.timer_us / 1000) */
              : 0;
        uint32_t frequency = _config.pwm_freq;
        set_Gpio_PWM(
          gpio_config.gpio,
          dutycycle,
          fade_duration,
          frequency,
          key);
        if (state == 0) {
          // Turn off PWM mode too
          createAndSetPortStatus_Mode_State(key, PIN_MODE_OUTPUT, state);
          GPIO_Write(
            PLUGIN_GPIO,
            gpio_config.gpio,
            state,
            PIN_MODE_OUTPUT);
        }
      }
      break;
      case P098_config_struct::PWM_mode_type::MAX_TYPE:
        break;
    }
  }
}

# if P098_FEATURE_STEP_DIR
void P098_data_struct::startStepping(bool forward)
{
  setPinState(_config.motorRev, forward ? 0 : 1);

  if (!checkValidPortRange(PLUGIN_GPIO, _config.motorFwd.gpio)) { return; }

  const int64_t distance = getRemaining(forward);

  if (distance <= 0) {
    // Already there, checkPosition() will handle the state.
    return;
  }

  // Direction must be stable before the first step, DRV8825 needs 650 nsec.
  delayMicroseconds(5);

  stepFreq = _config.pwm_freq == 0 ? 1000 : _config.pwm_freq;
  # ifdef ESP8266

  // Limits of the software PWM
  stepFreq = constrain(stepFreq, 100u, 40000u);
  # endif // ifdef ESP8266

  stepForward  = forward;
  stepStartPos = position;
  stepping     = true;

  // Duty cycle has no effect on the speed, so use a fixed 50% for the widest possible pulse.
  uint32_t frequency = stepFreq;
  uint32_t key;

  if (!set_Gpio_PWM(_config.motorFwd.gpio, 512, 0, frequency, key)) {
    addLog(LOG_LEVEL_ERROR, F("PWM motor: Cannot start Step signal"));
  }

  if (!checkValidPortRange(PLUGIN_GPIO, _config.encoder.gpio)) {
    // No encoder, so position is based on the elapsed time
    stepStart_us = getMicros64();

    if ((pos_dest != INT_MIN) && (pos_dest != INT_MAX)) {
      stepTarget = static_cast<uint32_t>(distance);
      armStepTimer();
    }
  }
}

void P098_data_struct::stopStepping()
{
  if (stepping) {
    disarmStepTimer();

    if (!stepTimerExpired) {
      cutStepSignal();
    }
    updateStepPosition();

    # ifdef ESP32

    // Release the PWM channel.
    // Don't use set_Gpio_PWM with duty cycle 0, as that may output a low level, being an extra step when inverted.
    detachLedChannel(_config.motorFwd.gpio);
    # endif // ifdef ESP32
  }
  stepping         = false;
  stepTimerArmed   = false;
  stepTimerExpired = false;
  stepStart_us     = 0;

  setPinState(_config.motorFwd, 0);
}

void P098_data_struct::armStepTimer()
{
  // End the signal halfway the idle level following the last active edge, to not get a truncated or extra pulse.
  // Computed in quarters of a period. The active edge is the falling edge when inverted.
  uint64_t quarters = 4ull * stepTarget + (_config.motorFwd.inverted ? 1 : -1);

  # ifdef ESP32

  // LEDC applies the duty cycle at the next timer overflow, so the pin is low during the first period.
  // When inverted, that initial change to low already is the first active edge.
  if (!_config.motorFwd.inverted) {
    quarters += 4;
  }
  # endif // ifdef ESP32

  stepDuration_us  = (quarters * 250000ull) / stepFreq;
  stepTimerExpired = false;

  # ifdef ESP32
  stepTimerArmed = stepTimer != nullptr;

  if (stepTimerArmed && (esp_timer_start_once(stepTimer, stepDuration_us) != ESP_OK)) {
    stepTimerArmed = false;
  }
  # endif // ifdef ESP32
  # ifdef ESP8266

  // SDK timer only has msec resolution, any extra steps are accounted for in getStepPositionAt()
  const uint64_t duration_ms = (stepDuration_us + 999) / 1000;

  // Max. supported by os_timer_arm, for longer moves rely on checkPosition()
  stepTimerArmed = (stepTimer != nullptr) && (duration_ms <= 6870947ull);

  if (stepTimerArmed) {
    os_timer_arm(stepTimer, static_cast<uint32_t>(duration_ms), 0);
  }
  # endif // ifdef ESP8266
}

void P098_data_struct::disarmStepTimer()
{
  if (!stepTimerArmed) { return; }
  # ifdef ESP32

  if (esp_timer_stop(stepTimer) != ESP_OK) {
    // Timer no longer active, so the callback was already called or is being executed right now on another core.
    for (uint8_t i = 0; i < 10 && !stepTimerExpired; ++i) {
      delay(1);
    }
  }
  # endif // ifdef ESP32
  # ifdef ESP8266
  os_timer_disarm(stepTimer);
  # endif // ifdef ESP8266
}

void P098_data_struct::cutStepSignal()
{
  const uint8_t idleLevel = _config.motorFwd.low();

  # ifdef ESP32

  // Only disconnect the PWM signal from the pin, the PWM channel is released in stopStepping()
  const gpio_num_t gpio = static_cast<gpio_num_t>(_config.motorFwd.gpio);
  gpio_set_level(gpio, idleLevel);
  gpio_set_direction(gpio, GPIO_MODE_INPUT_OUTPUT);
  esp_rom_gpio_connect_out_signal(gpio, SIG_GPIO_OUT_IDX, false, false);
  # endif // ifdef ESP32
  # ifdef ESP8266

  // Also stops the PWM waveform
  digitalWrite(_config.motorFwd.gpio, idleLevel);
  # endif // ifdef ESP8266
  stepEnd_us = getMicros64();
}

void P098_data_struct::stepTimerCallback(void *arg)
{
  // Not called from an ISR, but from the esp_timer task (ESP32) or SDK context (ESP8266)
  P098_data_struct *self = static_cast<P098_data_struct *>(arg);

  self->cutStepSignal();
  self->stepTimerExpired = true; // Must be last, see disarmStepTimer()
}

void P098_data_struct::updateStepPosition()
{
  if (stepStart_us == 0) { return; }

  position = getStepPositionAt(getMicros64());

  // The ISR stored the last computed position, which may be outdated by the time between 2 calls to loop()
  for (volatile P098_limit_switch_state *sw : { &limitA, &limitB }) {
    const uint64_t lastChanged_us = sw->lastChanged_us;

    if ((sw->state == P098_limit_switch_state::State::TriggerWaitBounce) && (lastChanged_us >= stepStart_us)) {
      sw->triggerpos = getStepPositionAt(lastChanged_us);
    }
  }
}

int P098_data_struct::getStepPositionAt(uint64_t time_us) const
{
  int64_t steps = 0;

  if (stepTimerExpired && (time_us >= stepEnd_us)) {
    // Include the steps made when the timer was handled too late.
    const int64_t late_us = static_cast<int64_t>(stepEnd_us - stepStart_us) - static_cast<int64_t>(stepDuration_us);
    steps = stepTarget + (late_us * static_cast<int64_t>(stepFreq)) / 1000000ll;
  } else {
    // Always compute from the start of the move, so no fractional steps get lost.
    steps = static_cast<int64_t>(((time_us - stepStart_us) * stepFreq) / 1000000ull);

    if (stepTimerArmed && (steps >= stepTarget)) {
      // Last step is only finished when the timer has expired
      steps = static_cast<int64_t>(stepTarget) - 1;
    }
  }
  return static_cast<int>(stepForward ? stepStartPos + steps : stepStartPos - steps);
}
# endif // if P098_FEATURE_STEP_DIR

bool P098_data_struct::setPinMode(const P098_GPIO_config& gpio_config)
{
  if (checkValidPortRange(PLUGIN_GPIO, gpio_config.gpio)) {
    pinMode(gpio_config.gpio, gpio_config.pullUp ? INPUT_PULLUP : INPUT);
    return true;
  }
  return false;
}

void P098_data_struct::check_limit_switch(
  const P098_GPIO_config          & gpio_config,
  volatile P098_limit_switch_state& switch_state)
{
  if (gpio_config.gpio == -1) {
    return;
  }
  // State is changed first in ISR, but compared after values are copied.
  const int triggerpos          = switch_state.triggerpos;
  const uint64_t lastChanged_us = switch_state.lastChanged_us;

  if (switch_state.state == P098_limit_switch_state::State::TriggerWaitBounce) {
    if (lastChanged_us != 0) {
      const uint64_t timeSinceLastTrigger = getMicros64() - lastChanged_us;

      if (timeSinceLastTrigger > gpio_config.timer_us) {
        mark_limit_switch_state(triggerpos, switch_state);
      }
    }
  }
}

void P098_data_struct::mark_limit_switch_state(
    int triggerpos, 
    volatile P098_limit_switch_state& switch_state)
{
  if (!switch_state.switchposSet) {
    switch_state.switchpos    = triggerpos;
    switch_state.switchposSet = true;
  }

  // Perform an extra check here on the state as it may have changed in the ISR call
  if (switch_state.state == P098_limit_switch_state::State::TriggerWaitBounce) {
    switch_state.state = P098_limit_switch_state::State::High;
  }
}

bool P098_data_struct::check_encoder_timeout(const P098_GPIO_config & gpio_config)
{
  if (gpio_config.gpio == -1) {
    return false;
  }
  if (enc_lastChanged_us == 0) {
    return false;
  }
  const bool expired = usecPassedSince_volatile(enc_lastChanged_us) > static_cast<int64_t>(_config.encoder.timer_us);
  if (!expired) {
    return false;
  }
  switch (state) {
    case P098_data_struct::State::RunFwd:
    {
      mark_limit_switch_state(position, limitB);
      break;
    }
    case P098_data_struct::State::RunRev:
    {
      mark_limit_switch_state(position, limitA);
      break;
    }
    default:
      return false;
  }
  return true;
}

void ISR_PREFIX P098_data_struct::process_limit_switch(
  const P098_GPIO_config          & gpio_config,
  volatile P098_limit_switch_state& switch_state,
  int                               position)
{
  ISR_noInterrupts();
  {
    // Don't call gpio_config.readState() here
    const bool pinState        = 
      (DIRECT_pinRead_ISR(gpio_config.gpio) != 0) ^ gpio_config.inverted;
    const uint64_t currentTime = getMicros64();


    switch (switch_state.state) {
      case P098_limit_switch_state::State::Low:

        if (pinState) {
          switch_state.state          = P098_limit_switch_state::State::TriggerWaitBounce;
          switch_state.lastChanged_us = currentTime;
          switch_state.triggerpos     = position;
        }
        break;
      case P098_limit_switch_state::State::TriggerWaitBounce:
      {
        // Do not evaluate the debounce time here, evaluate in the loop
        if (pinState) {
          // Only situation we can get here is when we missed a low state interrupt.
          switch_state.lastChanged_us = currentTime;
          switch_state.triggerpos     = position;
        } else {
          switch_state.state          = P098_limit_switch_state::State::Low;
          switch_state.lastChanged_us = 0;
          switch_state.triggerpos     = 0;
        }
        break;
      }
      case P098_limit_switch_state::State::High:

        if (!pinState) {
          switch_state.state          = P098_limit_switch_state::State::Low;
          switch_state.lastChanged_us = 0;
          switch_state.triggerpos     = 0;
        }
        break;
    }
  }
  ISR_interrupts(); // enable interrupts again.
}

void ISR_PREFIX P098_data_struct::ISRlimitA(P098_data_struct *self)
{
  process_limit_switch(self->_config.limitA, self->limitA, self->position);
}

void ISR_PREFIX P098_data_struct::ISRlimitB(P098_data_struct *self)
{
  process_limit_switch(self->_config.limitB, self->limitB, self->position);
}

void ISR_PREFIX P098_data_struct::ISRencoder(P098_data_struct *self)
{
  ISR_noInterrupts();

  switch (self->state) {
    case P098_data_struct::State::RunFwd:
      ++(self->position);
      break;
    case P098_data_struct::State::RunRev:
      --(self->position);
      break;
    default:
      ISR_interrupts(); // enable interrupts again.
      return;
  }
  self->enc_lastChanged_us = getMicros64();
  ISR_interrupts(); // enable interrupts again.
}

#endif // ifdef USES_P098
