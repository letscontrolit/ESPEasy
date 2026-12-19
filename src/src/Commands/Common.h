#ifndef COMMAND_COMMON_H
#define COMMAND_COMMON_H

#include <ctype.h>

#include "../../ESPEasy_common.h"

#include "../Commands/InternalCommands_decoder.h"

#include "../DataStructs/ESPEasy_EventStruct.h"

#include <IPAddress.h>

// Simple struct to be used in handling commands.
// By packing all into a struct, the macro calling do_command_case generates a lot less code
// resulting in a smaller binary.
struct command_case_data {
  command_case_data() = delete;
  command_case_data(const char         *cmd,
                    struct EventStruct *event,
                    const char         *line);


  String              cmd_lc;
  const char         *cmd;
  struct EventStruct *event;
  const String        line;
  String              status;
  ESPEasy_cmd_e       cmd_e = ESPEasy_cmd_e::NotMatched;
  bool                retval = false;
};


bool allowedRestricted(EventValueSource::Enum eventSource);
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


String Command_GetORSetIP(command_case_data& data,
                          const __FlashStringHelper * targetDescription,
                          uint8_t               *IP,
                          const IPAddress&    dhcpIP,
                          int                 arg);


String Command_GetORSetString(command_case_data& data,
                              const __FlashStringHelper * targetDescription,
                              char               *target,
                              size_t              len,
                              int                 arg);


String Command_GetORSetBool(command_case_data& data,
                            const __FlashStringHelper * targetDescription,
                            bool               *value,
                            int                 arg);

#if FEATURE_ETHERNET
String Command_GetORSetETH(command_case_data& data,
                            const __FlashStringHelper * targetDescription,
                            const __FlashStringHelper * valueToString,
                            uint8_t            *value,
                            int                 arg);
#endif

String Command_GetORSetUInt32_t(command_case_data& data,
                                const __FlashStringHelper * targetDescription,
                                uint32_t           *value,
                                int                 arg);

String Command_GetORSetFloatMinMax(command_case_data& data,
                                   const __FlashStringHelper * targetDescription,
                                   float              *value,
                                   int                 arg,
                                   float               _min,
                                   float               _max);

#endif // COMMAND_COMMON_H
