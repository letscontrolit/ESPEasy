#include "../PluginStructs/P162_data_struct.h"

#ifdef USES_P162

# include "../PluginStructs/P162_data_struct.h"
# include "../Helpers/Hardware_SPI.h"

# include <SPI.h>

// Needed also here for PlatformIO's library finder as the .h file
// is in a directory which is excluded in the src_filter

P162_data_struct::P162_data_struct(int8_t  rstPin,
                                   int8_t  shdPin)
  : _rstPin(rstPin), _shdPin(shdPin)
{
}

P162_data_struct::~P162_data_struct() {
  //
}

bool P162_data_struct::plugin_init(struct EventStruct *event) {
  if (!validGpio(P162_CS_PIN) || !Settings.isSPI_validForTask(event->TaskIndex)) {
    return false;
  }
  pinMode(P162_CS_PIN, OUTPUT);
  _initialized = true;

  if (validGpio(_shdPin)) {
    // Only use hardware shutdown when both outputs should start in shutdown mode, else the chip must be active
    _shdState = (P162_SHUTDOWN_W0 && P162_SHUTDOWN_W1) ? LOW : HIGH;
    pinMode(_shdPin, OUTPUT);
    digitalWrite(_shdPin, _shdState);
  }

  if (validGpio(_rstPin)) {
    pinMode(_rstPin, OUTPUT);
    hw_reset();
    updateUserVars(event);
  }

  if (_initialized) {
    // Set default values
    if (P162_SHUTDOWN_W0) {
      _pot0_value = P162_SHUTDOWN_VALUE;
      write_pot(event, P162_POT0_SHUTDOWN, _pot0_value); // Value ignored for shutdown
    } else {
      _pot0_value = P162_INIT_W0;
      write_pot(event, P162_POT0_SEL, _pot0_value);
    }

    if (P162_SHUTDOWN_W1) {
      _pot1_value = P162_SHUTDOWN_VALUE;
      write_pot(event, P162_POT1_SHUTDOWN, _pot1_value); // Value ignored for shutdown
    } else {
      _pot1_value = P162_INIT_W1;
      write_pot(event, P162_POT1_SEL, _pot1_value);
    }
    updateUserVars(event);
  } else {
    addLog(LOG_LEVEL_ERROR, F("Digipot: Initialization failed, SPI/CS not configured."));
  }

  return _initialized;
}

/****************************************************
 * Reset the chip if a reset pin is configured
 ***************************************************/
bool P162_data_struct::hw_reset() {
  if (validGpio(_rstPin)) {
    _pot0_value = P162_RESET_VALUE;
    _pot1_value = P162_RESET_VALUE;
    digitalWrite(_rstPin, LOW);
    delayMicroseconds(1); // Reset requires low signal for at least 150 nsec, so 1 microsecond should suffice
    digitalWrite(_rstPin, HIGH);
    #ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_INFO, F("Digipot: Hardware reset applied."));
    #endif // ifndef BUILD_NO_DEBUG
    return true;
  }
  return false;
}

/****************************************************
 * End hardware shutdown, returns true if it was active
 ***************************************************/
bool P162_data_struct::release_hw_shutdown() {
  if (validGpio(_shdPin) && (LOW == _shdState)) {
    _shdState = HIGH;
    digitalWrite(_shdPin, _shdState);
    return true;
  }
  return false;
}

/*********************************************************************************************
 * Handle command processing
 ********************************************************************************************/
bool P162_data_struct::plugin_write(struct EventStruct *event,
                                    String            & string) {
  bool success     = false;
  const String cmd = parseString(string, 1);

  if (equals(cmd, F("digipot"))) {
    const String sub    = parseString(string, 2);
    const bool   hasPar = !parseString(string, 3).isEmpty();

    // digipot,reset : Reset via configured RST pin else via software to initial state (both channels at 128)
    if (equals(sub, F("reset"))) { // Reset the digipot
      release_hw_shutdown();
      success = hw_reset();        // if the reset pin is configured

      if (success) {
        updateUserVars(event);
      } else {
        _pot0_value = P162_RESET_VALUE;
        _pot1_value = P162_RESET_VALUE;
        updateUserVars(event);
        write_pot(event, P162_BOTH_POT_SEL, _pot0_value); // Single command
        success = true;
        #ifndef BUILD_NO_DEBUG
        addLog(LOG_LEVEL_INFO, F("Digipot: Software reset applied."));
        #endif // ifndef BUILD_NO_DEBUG
      }
    } else

    // digipit,shutdown[,pot] : Shutdown pot 0, 1 or both (2), via hardware if both and pin shutdown configured
    if (equals(sub, F("shutdown")) && (event->Par2 >= 0) && (event->Par2 <= 2)) { // Pot range: 0..2
      if (((hasPar && (2 == event->Par2)) || !hasPar) && validGpio(_shdPin)) {    // no params or param = 2 (both) and shutdown pin defined
        _shdState = LOW;
        digitalWrite(_shdPin, _shdState);
        _pot0_value = P162_SHUTDOWN_VALUE;
        _pot1_value = P162_SHUTDOWN_VALUE;
        updateUserVars(event);
        success = true;
      } else {
        uint8_t shd = P162_BOTH_POT_SHUTDOWN;

        if (hasPar && (0 == event->Par2)) {
          shd         = P162_POT0_SHUTDOWN;
          _pot0_value = P162_SHUTDOWN_VALUE;
        } else if (hasPar && (1 == event->Par2)) {
          shd         = P162_POT1_SHUTDOWN;
          _pot1_value = P162_SHUTDOWN_VALUE;
        }
        updateUserVars(event);
        write_pot(event, shd, 0);
        success = true;
      }
    } else

    // digipot,(0|1|2),<value> : Set pot 0, 1 or both (2) to <value>, where value = 0..255
    if (isdigit(parseString(string, 2)[0]) && (event->Par1 >= 0) && (event->Par1 <= 2)) {
      if (hasPar && (event->Par2 >= 0) && (event->Par2 <= 255)) { // Argument mandatory
        uint8_t sel = P162_BOTH_POT_SEL;

        // The SHDN pin controls both pots, so when setting a single pot, keep the other pot in (software) shutdown
        if (release_hw_shutdown() && (2 != event->Par1)) {
          write_pot(event, 0 == event->Par1 ? P162_POT1_SHUTDOWN : P162_POT0_SHUTDOWN, 0);
        }

        if (0 == event->Par1) {
          sel         = P162_POT0_SEL;
          _pot0_value = event->Par2;
        } else if (1 == event->Par1) {
          sel         = P162_POT1_SEL;
          _pot1_value = event->Par2;
        } else {
          _pot0_value = event->Par2;
          _pot1_value = event->Par2;
        }
        updateUserVars(event);
        write_pot(event, sel, event->Par2);
        success = true;
      }
    }
  }

  return success;
}

/********************************************************************************************
 * Write to pot
 *******************************************************************************************/
void P162_data_struct::write_pot(
  struct EventStruct *event,
  uint8_t cmd,
  uint8_t val) {
  if (!_initialized) { return; }

  auto spi_ptr = getSPIBusForTask(event->TaskIndex);
  if (!spi_ptr) return;

  const uint8_t csPin = P162_CS_PIN;

  // set the CS pin to low to select the chip:
  digitalWrite(csPin, LOW);

  // send the command and value via SPI:
  spi_ptr->transfer(cmd);
  spi_ptr->transfer(val);

  // Set the CS pin high to execute the command:
  digitalWrite(csPin, HIGH);
}

/*********************************************************************************
 * Set current values to UserVar
 ********************************************************************************/
void P162_data_struct::updateUserVars(struct EventStruct *event) {
  const int16_t pot0_old = UserVar.getFloat(event->TaskIndex, 0, true);
  const int16_t pot1_old = UserVar.getFloat(event->TaskIndex, 1, true);

  UserVar.setFloat(event->TaskIndex, 0, _pot0_value);
  UserVar.setFloat(event->TaskIndex, 1, _pot1_value);

  if (P162_CHANGED_EVENTS && ((pot0_old != _pot0_value) || (pot1_old != _pot1_value))) {
    sendData(event);
  }

  if (loglevelActiveFor(LOG_LEVEL_INFO)) {
    addLog(LOG_LEVEL_INFO, strformat(F("Digipot: W0 = %d, W1 = %d"), _pot0_value, _pot1_value));
  }
}

#endif // ifdef USES_P162
