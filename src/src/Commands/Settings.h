#ifndef COMMAND_SETTINGS_H
#define COMMAND_SETTINGS_H

#include "../../ESPEasy_common.h"

#include "../Commands/Common.h"

String Command_Settings_Build(struct EventStruct *event, const char* Line);
String Command_Settings_Unit(struct EventStruct *event, const char* Line);
String Command_Settings_Name(command_case_data& data);
String Command_Settings_Password(command_case_data& data);
const __FlashStringHelper * Command_Settings_Password_Clear(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_Settings_Save(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_Settings_Load(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_Settings_Print(struct EventStruct *event, const char* Line);
const __FlashStringHelper * Command_Settings_FactoryReset(struct EventStruct *event, const char* Line);

#endif // COMMAND_SETTINGS_H
