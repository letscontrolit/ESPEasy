#ifndef COMMAND_COMMON_H
#define COMMAND_COMMON_H

#include <ctype.h>

#include "../../ESPEasy_common.h"

#include "../DataStructs/ESPEasy_EventStruct.h"

#include <IPAddress.h>

inline bool allowedRestricted(EventValueSource::Enum eventSource);
bool allowedRestricted(struct EventStruct *event);

// Simple function to return "Ok", to avoid flash string duplication in the firmware.
const __FlashStringHelper * return_command_success_flashstr();
const __FlashStringHelper * return_command_failed_flashstr();

const __FlashStringHelper * return_command_boolean_result_flashstr(bool success);

const __FlashStringHelper * return_command_failed_access_denied_flashstr();

String return_command_success();
String return_command_failed();
String return_command_failed_access_denied();


const __FlashStringHelper * return_incorrect_nr_arguments();
const __FlashStringHelper * return_incorrect_source();
const __FlashStringHelper * return_not_connected();

String return_result(struct EventStruct *event,
                     const __FlashStringHelper * result);

String return_result(struct EventStruct *event,
                     const String      & result);

const __FlashStringHelper * return_see_serial(struct EventStruct *event);


String Command_GetORSetIP(struct EventStruct *event,
                          const __FlashStringHelper * targetDescription,
                          const char         *Line,
                          uint8_t               *IP,
                          const IPAddress&    dhcpIP,
                          int                 arg,
                          bool                sensitiveInfo = false);

String Command_GetORSetString(struct EventStruct *event,
                              const __FlashStringHelper * targetDescription,
                              const char         *Line,
                              char               *target,
                              size_t              len,
                              int                 arg,
                              bool                sensitiveInfo = false
                              );

String Command_GetORSetBool(struct EventStruct *event,
                            const __FlashStringHelper * targetDescription,
                            const char         *Line,
                            bool               *value,
                            int                 arg,
                            bool                sensitiveInfo = false);

#if FEATURE_ETHERNET
String Command_GetORSetETH(struct EventStruct *event,
                            const __FlashStringHelper * targetDescription,
                            const __FlashStringHelper * valueToString,
                            const char         *Line,
                            uint8_t            *value,
                            int                 arg,
                            bool                sensitiveInfo = false);
#endif

String Command_GetORSetUInt32_t(struct EventStruct *event,
                                const __FlashStringHelper * targetDescription,
                                const char         *Line,
                                uint32_t           *value,
                                int                 arg,
                                bool                sensitiveInfo = false);

String Command_GetORSetFloatMinMax(struct EventStruct *event,
                                   const __FlashStringHelper * targetDescription,
                                   const char         *Line,
                                   float              *value,
                                   int                 arg,
                                   float               _min,
                                   float               _max,
                                   bool                sensitiveInfo = false);

#endif // COMMAND_COMMON_H
