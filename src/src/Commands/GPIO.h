#ifndef COMMAND_GPIO_H
#define COMMAND_GPIO_H

#include "../../ESPEasy_common.h"


// FIXME TD-er: This fwd declaration should not be in .h file.
// Only needed till GPIO can be set from ESPEasy core.
void createAndSetPortStatus_Mode_State(uint32_t key, uint8_t newMode, int8_t newState);


const __FlashStringHelper * Command_GPIO(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_Toggle(struct EventStruct *event, const char* Line);
#ifdef ESP32
// GPIODrive,<gpio>[,<0..3>] Get or set (runtime only) drive strength GPIO_DRIVE_CAP_0 ... GPIO_DRIVE_CAP_3
const __FlashStringHelper * Command_GPIO_Drive(struct EventStruct *event, const char* Line);
#endif // ifdef ESP32
const __FlashStringHelper * Command_GPIO_PWM(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_Tone(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_RTTTL(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_Pulse(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_LongPulse(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_LongPulse_Ms(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_Monitor(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_UnMonitor(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_Status(struct EventStruct *event, const char* Line);

#ifdef USES_P009
const __FlashStringHelper * Command_GPIO_McpGPIORange(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_McpGPIOPattern(struct EventStruct *event, const char* Line);
#endif

#ifdef USES_P019
const __FlashStringHelper * Command_GPIO_PcfGPIORange(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_PcfGPIOPattern(struct EventStruct *event, const char* Line);
#endif

const __FlashStringHelper * Command_GPIO_Mode(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_ModeRange(struct EventStruct *event, const char* Line);

const __FlashStringHelper * Command_GPIO_MonitorRange(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_GPIO_UnMonitorRange(struct EventStruct *event, const char* Line);

bool getGPIOPinStateValues(String& str);

#endif // COMMAND_GPIO_H
