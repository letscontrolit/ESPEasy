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
  cmd_e       = match_ESPEasy_internal_command(cmd_lc);
  accessGroup = getEventValueSourceGroup(cmd_e);
}

bool command_case_data::allowRead()
{
  // Same as allowWrite(), only check for CREDENTIALS differs
  if (accessGroup == EventValueSourceGroup::Enum::CREDENTIALS)
  {
    status = return_command_failed_access_denied();
    return false;
  }
  return allowWrite();
}

bool command_case_data::allowWrite()
{
  free_string(status);

  switch (accessGroup)
  {
    case EventValueSourceGroup::Enum::ALL:

      if (EventValueSource::partOfGroup(event->Source, accessGroup)) {
        return true;
      } else {
        status = return_incorrect_source();
        return false;
      }
    case EventValueSourceGroup::Enum::RESTRICTED_LOCAL_ONLY:

      if ((EventValueSource::Enum::VALUE_SOURCE_SERIAL != event->Source) &&
          EventValueSource::isExternalSource(event->Source))
      {
        status = return_incorrect_source();
        return false;
      }

    // fall through
    case EventValueSourceGroup::Enum::CREDENTIALS:
    // fall through
    case EventValueSourceGroup::Enum::RESTRICTED:

      if (EventValueSource::allowedRestricted(event->Source)) {
        return true;
      }
  }
  status = return_command_failed_access_denied();
  return false;
}

bool command_case_data::allowExecute()
{
  // FIXME TD-er: Do we need a separate "allowExecute" ?
  return allowWrite();
}

// Simple function to return "Ok", to avoid flash string duplication in the firmware.
const __FlashStringHelper* return_command_success_flashstr() { return F("OK"); }

const __FlashStringHelper* return_command_failed_flashstr()  { return F("Failed"); }

const __FlashStringHelper* return_command_boolean_result_flashstr(bool success)
{
  return success ? return_command_success_flashstr() : return_command_failed_flashstr();
}

const __FlashStringHelper* return_command_failed_access_denied_flashstr() { return F("Denied"); }

String                     return_command_success()                       { return return_command_success_flashstr(); }

String                     return_command_failed()                        { return return_command_failed_flashstr(); }

String                     return_command_failed_access_denied()          { return return_command_failed_access_denied_flashstr(); }

const __FlashStringHelper* return_incorrect_nr_arguments()                { return F("Too many arguments, try using quotes!"); }

const __FlashStringHelper* return_incorrect_source()                      { return F("Command not allowed from this source!"); }

const __FlashStringHelper* return_not_connected()                         { return F("Not connected to WiFi"); }

String                     return_result(struct EventStruct        *event,
                                         const __FlashStringHelper *result)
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

const __FlashStringHelper* return_see_serial(struct EventStruct *event)
{
  return (event->Source == EventValueSource::Enum::VALUE_SOURCE_SERIAL)
    ? return_command_success_flashstr()
    : F("Output sent to serial");
}

String Command_GetORSetIP(command_case_data        & data,
                          const __FlashStringHelper *targetDescription,
                          uint8_t                   *IP,
                          const IPAddress          & dhcpIP,
                          int                        arg)
{
  String TmpStr1;

  if (GetArgv(data.line.c_str(), TmpStr1, arg + 1)) {
    if (!data.allowWrite()) { return return_command_failed_access_denied(); }

    if (!str2ip(TmpStr1, IP)) {
      return return_result(data.event, concat(F("Invalid parameter: "), TmpStr1));
    }
    return return_command_success();
  } else if (!data.allowRead()) {
    return return_command_failed_access_denied();
  }

  String result = targetDescription;

  if (useStaticIP()) {
    result += formatIP(IP);
  } else {
    result += formatIP(dhcpIP);
    result += F("(DHCP)");
  }
  return return_result(data.event, result);
}

String Command_GetORSetString(command_case_data        & data,
                              const __FlashStringHelper *targetDescription,
                              char                      *target,
                              size_t                     len,
                              int                        arg)
{
  String TmpStr1;

  if (GetArgv(data.line.c_str(), TmpStr1, arg + 1)) {
    if (!data.allowWrite()) { return return_command_failed_access_denied(); }

    if (TmpStr1.length() >= len) { // Keep 1 byte for the terminating 0
      String result = concat(targetDescription, F(" is too large. max size is "));
      result += len > 0 ? (len - 1) : 0;
      return return_result(data.event, result);
    }

    safe_strncpy(target, TmpStr1, len);

    return return_command_success();
  } else if (!data.allowRead()) {
    return return_command_failed_access_denied();
  }

  String result = targetDescription;
  result += target;
  return return_result(data.event, result);
}

String Command_GetORSetBool(command_case_data        & data,
                            const __FlashStringHelper *targetDescription,
                            bool                      *value,
                            int                        arg)
{
  String TmpStr1;

  if (GetArgv(data.line.c_str(), TmpStr1, arg + 1)) {
    if (!data.allowWrite()) { return return_command_failed_access_denied(); }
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
  } else if (!data.allowRead()) {
    return return_command_failed_access_denied();
  }

  return return_result(data.event, concat(targetDescription, boolToString(*value)));
}

#if FEATURE_ETHERNET

String Command_GetORSetETH(command_case_data        & data,
                           const __FlashStringHelper *targetDescription,
                           const __FlashStringHelper *valueToString,
                           uint8_t                   *value,
                           int                        arg)
{
  bool hasArgument = false;
  {
    // Check if command is valid. Leave in separate scope to delete the TmpStr1
    String TmpStr1;

    if (GetArgv(data.line.c_str(), TmpStr1, arg + 1)) {
      if (!data.allowWrite()) { return return_command_failed_access_denied(); }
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
    if (!data.allowRead()) {
      return return_command_failed_access_denied();
    }
    result += valueToString;
  }
  return return_result(data.event, result);
}

#endif // if FEATURE_ETHERNET

String Command_GetORSetUInt32_t(command_case_data        & data,
                                const __FlashStringHelper *targetDescription,
                                uint32_t                  *value,
                                int                        arg)
{
  String TmpStr1;

  if (GetArgv(data.line.c_str(), TmpStr1, arg + 1)) {
    if (!data.allowWrite()) { return return_command_failed_access_denied(); }
    uint32_t tmp_int{};

    if (validUIntFromString(TmpStr1, tmp_int)) {
      *value = tmp_int;
    }
    return return_command_success();
  } else if (!data.allowRead()) {
    return return_command_failed_access_denied();
  }

  String result = targetDescription;
  result += *value;
  return return_result(data.event, result);
}

String Command_GetORSetFloatMinMax(command_case_data        & data,
                                   const __FlashStringHelper *targetDescription,
                                   float                     *value,
                                   int                        arg,
                                   float                      _min,
                                   float                      _max)
{
  String TmpStr1;

  if (GetArgv(data.line.c_str(), TmpStr1, arg + 1)) {
    if (!data.allowWrite()) { return return_command_failed_access_denied(); }
    TmpStr1.toLowerCase();

    float tmp_float{};

    if (validFloatFromString(TmpStr1, tmp_float) &&
        definitelyGreaterThan(tmp_float, _min) &&
        definitelyLessThan(tmp_float, _max)) {
      *value = tmp_float;
    } else {
      return return_command_failed();
    }
  } else if (!data.allowRead()) {
    return return_command_failed_access_denied();
  }

  return return_result(data.event, concat(targetDescription, toString(*value)));
}
