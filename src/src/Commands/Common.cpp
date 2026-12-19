#include "../Commands/Common.h"

#include <ctype.h>
#include <IPAddress.h>

#include "../ESPEasyCore/Serial.h"

#include "../Globals/SecuritySettings.h"

#include "../Helpers/Networking.h"
#include "../Helpers/Numerical.h"
#include "../Helpers/StringConverter.h"

#include "../WebServer/AccessControl.h"
#include "../WebServer/ESPEasy_WebServer.h"

command_case_data::command_case_data(const char *cmd, struct EventStruct *event, const char *line) :
  cmd(cmd), event(event), line(line), retval(false)
{
  cmd_lc = cmd;
  cmd_lc.toLowerCase();
  cmd_e = match_ESPEasy_internal_command(cmd_lc);
}


bool allowedRestricted(EventValueSource::Enum eventSource)
{
  switch (eventSource)
  {
    case EventValueSource::Enum::VALUE_SOURCE_SERIAL:
      break;
    case EventValueSource::Enum::VALUE_SOURCE_MQTT:
    case EventValueSource::Enum::VALUE_SOURCE_RULES_RESTRICTED:
    case EventValueSource::Enum::VALUE_SOURCE_UDP:
    case EventValueSource::Enum::VALUE_SOURCE_NOT_SET:
      return !SecuritySettings.hasAdminPassword();
    case EventValueSource::Enum::VALUE_SOURCE_HTTP:
    case EventValueSource::Enum::VALUE_SOURCE_WEB_FRONTEND:
      return isLoggedIn(false);
    case EventValueSource::Enum::VALUE_SOURCE_RULES:
    case EventValueSource::Enum::VALUE_SOURCE_NR_VALUES:
    case EventValueSource::Enum::VALUE_SOURCE_SYSTEM:
      break;      
  }
  return true;
}


bool allowedRestricted(struct EventStruct *event)
{
  return allowedRestricted(event->Source);
}

// Simple function to return "Ok", to avoid flash string duplication in the firmware.
const __FlashStringHelper * return_command_success_flashstr() { return F("OK"); }
const __FlashStringHelper * return_command_failed_flashstr() { return F("Failed"); }

const __FlashStringHelper * return_command_boolean_result_flashstr(bool success) 
{
    return success ? return_command_success_flashstr() : return_command_failed_flashstr();
}

const __FlashStringHelper * return_command_failed_access_denied_flashstr()
{
  return F("Denied");
}


String return_command_success()
{
  return return_command_success_flashstr();
}

String return_command_failed()
{
  return return_command_failed_flashstr();
}

String return_command_failed_access_denied()
{
  return return_command_failed_access_denied_flashstr();
}

const __FlashStringHelper * return_incorrect_nr_arguments() { return F("Too many arguments, try using quotes!"); }
const __FlashStringHelper * return_incorrect_source() { return F("Command not allowed from this source!"); }
const __FlashStringHelper * return_not_connected() { return F("Not connected to WiFi"); }

String return_result(struct EventStruct *event,
                     const __FlashStringHelper * result)
{
  serialPrintln();
  serialPrintln(result);

  if (event->Source == EventValueSource::Enum::VALUE_SOURCE_SERIAL) {
    return return_command_success();
  }
  return result;
}

String return_result(struct EventStruct *event, const String& result)
{
  serialPrintln();
  serialPrintln(result);

  if (event->Source == EventValueSource::Enum::VALUE_SOURCE_SERIAL) {
    return return_command_success();
  }
  return result;
}


const __FlashStringHelper * return_see_serial(struct EventStruct *event)
{
  return (event->Source == EventValueSource::Enum::VALUE_SOURCE_SERIAL)
    ? return_command_success_flashstr() 
    : F("Output sent to serial");
}


static String Command_GetORSetIP(struct EventStruct *event,
                          const __FlashStringHelper * targetDescription,
                          const char         *Line,
                          uint8_t               *IP,
                          const IPAddress   & dhcpIP,
                          int                 arg,
                          bool                sensitiveInfo)
{
  {
    // Check if command is valid. Leave in separate scope to delete the TmpStr1
    String TmpStr1;

    if (GetArgv(Line, TmpStr1, arg + 1)) {
      if (!str2ip(TmpStr1, IP)) {
        return return_result(event, concat(F("Invalid parameter: "), TmpStr1));
      }
      return return_command_success();
    }
  }

  if (sensitiveInfo && !allowedRestricted(event)) {
    return return_command_failed_access_denied();
  }

  String result = targetDescription;

  if (useStaticIP()) {
    result += formatIP(IP);
  } else {
    result += formatIP(dhcpIP);
    result += F("(DHCP)");
  }
  return return_result(event, result);
}

String Command_GetORSetIP(command_case_data& data,
                          const __FlashStringHelper * targetDescription,
                          uint8_t               *IP,
                          const IPAddress&    dhcpIP,
                          int                 arg)
{
  return Command_GetORSetIP(
    data.event,
    targetDescription,
    data.line.c_str(),
    IP,
    dhcpIP,
    arg,
    getEventValueSourceGroup(data.cmd_e) == EventValueSourceGroup::Enum::RESTRICTED);
}

static String Command_GetORSetString(
  struct EventStruct *event,
  const __FlashStringHelper * targetDescription,
  const char         *Line,
  char               *target,
  size_t              len,
  int                 arg,
  bool                sensitiveInfo)
{
  {
    // Check if command is valid. Leave in separate scope to delete the TmpStr1
    String TmpStr1;

    if (GetArgv(Line, TmpStr1, arg + 1)) {
      if (TmpStr1.length() > len) {
        String result = concat(targetDescription, F(" is too large. max size is "));
        result += len;
        return return_result(event, result);
      }

      safe_strncpy(target, TmpStr1, len);

      return return_command_success();
    }
  }

  if (sensitiveInfo && !allowedRestricted(event)) {
    return return_command_failed_access_denied();
  }

  String result = targetDescription;
  result += target;
  return return_result(event, result);
}

String Command_GetORSetString(command_case_data& data,
                              const __FlashStringHelper * targetDescription,
                              char               *target,
                              size_t              len,
                              int                 arg)
{
  return Command_GetORSetString(
    data.event,
    targetDescription,
    data.line.c_str(),
    target,
    len,
    arg,
    getEventValueSourceGroup(data.cmd_e) == EventValueSourceGroup::Enum::RESTRICTED);
}


static String Command_GetORSetBool(struct EventStruct *event,
                            const __FlashStringHelper * targetDescription,
                            const char         *Line,
                            bool               *value,
                            int                 arg,
                            bool                sensitiveInfo)
{
  {
    // Check if command is valid. Leave in separate scope to delete the TmpStr1
    String TmpStr1;

    if (GetArgv(Line, TmpStr1, arg + 1)) {
      TmpStr1.toLowerCase();

      int32_t tmp_int = 0;
      if (validIntFromString(TmpStr1, tmp_int)) {
        *value = tmp_int > 0;
      }
      else if (equals(TmpStr1, F("on"))) { *value = true; }
      else if (equals(TmpStr1, F("true"))) { *value = true; }
      else if (equals(TmpStr1, F("off"))) { *value = false; }
      else if (equals(TmpStr1, F("false"))) { *value = false; }

      return return_command_success();
    }
  }

  if (sensitiveInfo && !allowedRestricted(event)) {
    return return_command_failed_access_denied();
  }

  return return_result(event, concat(targetDescription, boolToString(*value)));
}

String Command_GetORSetBool(command_case_data& data,
                            const __FlashStringHelper * targetDescription,
                            bool               *value,
                            int                 arg)
{
  return Command_GetORSetBool(
    data.event,
    targetDescription,
    data.line.c_str(),
    value,
    arg,
    getEventValueSourceGroup(data.cmd_e) == EventValueSourceGroup::Enum::RESTRICTED);
}


#if FEATURE_ETHERNET
static String Command_GetORSetETH(struct EventStruct *event,
                            const __FlashStringHelper * targetDescription,
                            const __FlashStringHelper * valueToString,
                            const char         *Line,
                            uint8_t            *value,
                            int                 arg,
                            bool                sensitiveInfo)
{
  bool hasArgument = false;
  {
    // Check if command is valid. Leave in separate scope to delete the TmpStr1
    String TmpStr1;

    if (GetArgv(Line, TmpStr1, arg + 1)) {
      hasArgument = true;
      TmpStr1.toLowerCase();

      int32_t tmp_int = 0;
      if (validIntFromString(TmpStr1, tmp_int)) {
        *value = static_cast<uint8_t>(tmp_int);
      }

      // FIXME TD-er: This should not be in a generic function, but rather pre-processed in the command itself


      // WiFi/Eth mode
      else if (equals(TmpStr1, F("wifi"))) { *value = 0; }
      else if (equals(TmpStr1, F("ethernet"))) { *value = 1; }

      // ETH clockMode
      else if (TmpStr1.startsWith(F("ext"))) { *value = 0; }
      else if (TmpStr1.indexOf(F("gpio0"))  != -1) { *value = 1; }
      else if (TmpStr1.indexOf(F("gpio16")) != -1) { *value = 2; }
      else if (TmpStr1.indexOf(F("gpio17")) != -1) { *value = 3; }
    }
  }

  String result = targetDescription;
  if (hasArgument) {
    result += *value;
  } else {
    if (sensitiveInfo && !allowedRestricted(event)) {
      return return_command_failed_access_denied();
    }

    result += valueToString;
  }
  return return_result(event, result);
}

String Command_GetORSetETH(command_case_data& data,
                            const __FlashStringHelper * targetDescription,
                            const __FlashStringHelper * valueToString,
                            uint8_t            *value,
                            int                 arg)
{
  return Command_GetORSetETH(
    data.event,
    targetDescription,
    valueToString,
    data.line.c_str(),
    value,
    arg,
    getEventValueSourceGroup(data.cmd_e) == EventValueSourceGroup::Enum::RESTRICTED);
}

#endif

static String Command_GetORSetUInt32_t(struct EventStruct *event,
                            const __FlashStringHelper * targetDescription,
                            const char         *Line,
                            uint32_t           *value,
                            int                 arg,
                            bool                sensitiveInfo)
{
  {
    // Check if command is valid. Leave in separate scope to delete the TmpStr1
    String TmpStr1;

    if (GetArgv(Line, TmpStr1, arg + 1)) {
      uint32_t tmp_int{};
      if (validUIntFromString(TmpStr1, tmp_int)) {
        *value = tmp_int;
      }
      return return_command_success();
    }
  }

  if (sensitiveInfo && !allowedRestricted(event)) {
    return return_command_failed_access_denied();
  }

  String result = targetDescription;
  result += *value;
  return return_result(event, result);
}


String Command_GetORSetUInt32_t(command_case_data& data,
                                const __FlashStringHelper * targetDescription,
                                uint32_t           *value,
                                int                 arg)
{
  return Command_GetORSetUInt32_t(
    data.event,
    targetDescription,
    data.line.c_str(),
    value,
    arg,
    getEventValueSourceGroup(data.cmd_e) == EventValueSourceGroup::Enum::RESTRICTED);
}

static String Command_GetORSetFloatMinMax(struct EventStruct        *event,
                                   const __FlashStringHelper *targetDescription,
                                   const char                *Line,
                                   float                     *value,
                                   int                        arg,
                                   float                      _min,
                                   float                      _max,
                                   bool                       sensitiveInfo)
{
  // Check if command is valid. Leave in separate scope to delete the TmpStr1
  String TmpStr1;

  if (GetArgv(Line, TmpStr1, arg + 1)) {
    TmpStr1.toLowerCase();

    float tmp_float{};

    if (validFloatFromString(TmpStr1, tmp_float) &&
        definitelyGreaterThan(tmp_float, _min) &&
        definitelyLessThan(tmp_float, _max)) {
      *value = tmp_float;
    } else {
      return return_command_failed();
    }
  } else if (sensitiveInfo && !allowedRestricted(event)) {
    return return_command_failed_access_denied();
  }

  return return_result(event, concat(targetDescription, toString(*value)));
}

String Command_GetORSetFloatMinMax(command_case_data& data,
                                   const __FlashStringHelper * targetDescription,
                                   float              *value,
                                   int                 arg,
                                   float               _min,
                                   float               _max)
{
  return Command_GetORSetFloatMinMax(
    data.event,
    targetDescription,
    data.line.c_str(),
    value,
    arg,
    _min,
    _max,
    getEventValueSourceGroup(data.cmd_e) == EventValueSourceGroup::Enum::RESTRICTED);
}
