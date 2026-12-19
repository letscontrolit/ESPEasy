#pragma once

// Layout of the per-pin settings byte (uint8_t):
// - Bits 0..4: PinBootState (room for 32 pin modes)
// - Bits 5..7: Drive strength on ESP32 (0 = default, 1..4 = GPIO_DRIVE_CAP_0..3)
#define PIN_BOOT_STATE_MASK       0x1F
#define PIN_DRIVE_STRENGTH_SHIFT  5
#define PIN_DRIVE_STRENGTH_MASK   0x07

// State is stored, so don't change order
enum class PinBootState {
  Default_state  = 0,
  Output_low     = 1,
  Output_high    = 2,
  Input_pullup   = 3,
  Input_pulldown = 4, // Only on ESP32 and GPIO16 on ESP82xx
  Input          = 5,

  // Options for later:
  // ANALOG (only on ESP32)
  // WAKEUP_PULLUP (only on ESP8266)
  // WAKEUP_PULLDOWN (only on ESP8266)
  // SPECIAL
  // FUNCTION_0 (only on ESP8266)
  // FUNCTION_1
  // FUNCTION_2
  // FUNCTION_3
  // FUNCTION_4
  // FUNCTION_5 (only on ESP32)
  // FUNCTION_6 (only on ESP32)

};
