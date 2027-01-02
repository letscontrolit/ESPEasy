#ifndef PLUGINSTRUCTS_P022_DATA_STRUCT_H
#define PLUGINSTRUCTS_P022_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"
#ifdef USES_P022


# define PLUGIN_022_PCA9685_MODE1   0x00 // location for Mode1 register address
# define PCA9685_MODE2              0x01 // location for Mode2 register address
# define PCA9685_MODE2_VALUES       0x20
# define PCA9685_LED0               0x06 // location for start of LED0 registers
# define PCA9685_ADDRESS            0x40 // I2C address
# define PCA9685_MAX_ADDRESS        0x7F
# define PCA9685_NUMS_ADDRESS       (PCA9685_MAX_ADDRESS - PCA9685_ADDRESS)
# define PCA9685_MAX_PINS           15
# define PCA9685_MAX_PWM            4095
# define PCA9685_MIN_FREQUENCY      23   // Min possible PWM cycle frequency
# define PCA9685_MAX_FREQUENCY      1500 // Max possible PWM cycle frequency
# define PCA9685_ALLLED_REG         (uint8_t)0xFA

// FIXME TD-er: This still uses a bitmask to keep track of what address was initialized.
// That's no longer needed as it is now a data struct object per task instead of per address.
// Administration per address is no longer needed as it may be behind a multiplexer,
// so multiple instances using the same address is now allowed.
struct P022_data_struct : public PluginTaskData_base {
  P022_data_struct() = default;
  virtual ~P022_data_struct() = default;

  bool p022_is_init(uint8_t address);

  bool p022_set_init(uint8_t address);

  bool p022_clear_init(uint8_t address);

  void Plugin_022_writeRegister(int  i2cAddress,
                                int  regAddress,
                                uint8_t data);

  void    Plugin_022_Off(int address,
                         int pin);

  void    Plugin_022_On(int address,
                        int pin);

  void    Plugin_022_Write(int address,
                           int Par1,
                           int Par2);

  // Start fading a pin, PWM values in range 0..PCA9685_MAX_PWM
  // When the pin is still fading, the new fade starts at the current value, and fromPwm is ignored.
  void startFade(int      pin,
                 uint16_t fromPwm,
                 uint16_t toPwm,
                 uint32_t duration_ms);

  // Stop fading a pin, or all pins when pin = -1
  void stopFade(int pin);

  // Write the next value for all pins that are fading, to be called from PLUGIN_FIFTY_PER_SECOND
  void processFades(int address);

  void Plugin_022_Frequency(int      address,
                            uint16_t freq);

  void Plugin_022_initialize(int address);


  static String P022_logPrefix(int address);
  static String P022_logPrefix(int address, const __FlashStringHelper * poststr);

  void initModeFreq(int address, uint8_t mode2, uint16_t freq);

  uint32_t initializeState_lo = 0;
  uint32_t initializeState_hi = 0;

private:

  struct P022_fade_t {
    uint32_t start       = 0;
    uint32_t duration_ms = 0;
    uint16_t fromPwm     = 0;
    uint16_t toPwm       = 0;
    uint16_t currentPwm  = 0;
  };

  void writePWM(int address,
                int Par1,
                int Par2);

  P022_fade_t _fades[PCA9685_MAX_PINS + 1]{};
  uint16_t    _activeFades = 0; // 1 bit per pin
};

#endif // ifdef USES_P022
#endif // ifndef PLUGINSTRUCTS_P022_DATA_STRUCT_H
