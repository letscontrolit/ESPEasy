#include "../Commands/Time.h"


#include "../../ESPEasy_common.h"


#include "../Commands/Common.h"

#include "../DataStructs/ESPEasy_EventStruct.h"

#include "../Globals/ESPEasy_time.h"
#include "../Globals/Settings.h"

#include "../Helpers/ESPEasy_time_calc.h"
#include "../Helpers/StringConverter.h"


String Command_NTPHost(command_case_data& data)
{
  return Command_GetORSetString(
    data, 
    F("NTPHost:"),
    Settings.NTPHost,
    sizeof(Settings.NTPHost),
    1);
}

String Command_useNTP(struct EventStruct *event, const char *Line)
{
  if (HasArgv(Line, 2)) {
    Settings.UseNTP(event->Par1);
  } else {
    return return_result(event, concat(F("UseNTP:"), boolToString(Settings.UseNTP())));
  }
  return return_command_success();
}

String Command_TimeZone(struct EventStruct *event, const char *Line)
{
  if (HasArgv(Line, 2)) {
    Settings.TimeZone = event->Par1;
  } else {
    return return_result(event, concat(F("TimeZone:"), static_cast<int>(Settings.TimeZone)));
  }
  return return_command_success();
}

String Command_DST(struct EventStruct *event, const char *Line)
{
  if (HasArgv(Line, 2)) {
    Settings.DST = event->Par1;
  } else  {
    return return_result(event, concat(F("DST:"),  boolToString(Settings.DST)));
  }
  return return_command_success();
}

// Parse 3 numbers, separated by separator, like "2027-01-31" or "12:34:56"
// Stops at the first unexpected character, leaving the remaining values unchanged.
// Not using sscanf() as that adds ~2.5 kB to the build, when nothing else in the build uses it.
static void parseDateTimeValues(const char *str, char separator, uint8_t maxDigitsFirst, int (&values)[3])
{
  for (uint8_t i = 0; i < 3; ++i) {
    if (i != 0) {
      if (*str != separator) { return; }
      ++str;
    }

    while (*str == ' ') { ++str; }
    const uint8_t maxDigits = i == 0 ? maxDigitsFirst : 2;
    uint8_t nrDigits        = 0;
    int     value           = 0;

    for (; nrDigits < maxDigits && *str >= '0' && *str <= '9'; ++nrDigits, ++str) {
      value = value * 10 + (*str - '0');
    }

    if (nrDigits == 0) { return; }
    values[i] = value;
  }
}

String Command_DateTime(struct EventStruct *event, const char *Line)
{
  String TmpStr1;

  if (GetArgv(Line, TmpStr1, 2)) {
    struct tm newtime;
    int ymd[3] = { 1970, 1, 1 };
    parseDateTimeValues(TmpStr1.c_str(), '-', 4, ymd);
    newtime.tm_year = ymd[0] - 1900;
    newtime.tm_mon  = ymd[1] - 1; // tm_mon starts at 0
    newtime.tm_mday = ymd[2];

    int hms[3] = { 0, 0, 0 };

    if (GetArgv(Line, TmpStr1, 3)) {
      parseDateTimeValues(TmpStr1.c_str(), ':', 2, hms);
    }
    newtime.tm_hour = hms[0];
    newtime.tm_min  = hms[1];
    newtime.tm_sec  = hms[2];

    // Please note the time set in this command is in UTC time, not local time.
    node_time.setExternalTimeSource(makeTime(newtime), timeSource_t::Manual_set);
  } else  {
    // serialPrintln();
    return return_result(event, concat(F("Datetime:"), node_time.getDateTimeString('-', ':', ' ')));
  }
  return return_command_success();
}