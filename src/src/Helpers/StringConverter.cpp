#include "../Helpers/StringConverter.h"


#include "../../_Plugin_Helper.h"

#include "../DataStructs/ESPEasy_EventStruct.h"
#include "../DataStructs/TimingStats.h"

#include "../ESPEasyCore/ESPEasy_Log.h"

#include "../Globals/Cache.h"

// #include "../Globals/CRCValues.h"
#include "../Globals/Device.h"
#include "../../ESPEasy/net/Globals/ESPEasyWiFiEvent.h"

// #include "../Globals/ESPEasy_time.h"
// #include "../Globals/MQTT.h"
#include "../Globals/Plugins.h"
#include "../Globals/Settings.h"

#include "../Helpers/Convert.h"

// #include "../Helpers/ESPEasy_Storage.h"
#include "../Helpers/Misc.h"
#include "../Helpers/Networking.h"
#include "../Helpers/Numerical.h"
#include "../Helpers/StringGenerator_System.h"
#include "../Helpers/StringParser.h"
#include "../Helpers/SystemVariables.h"


// #ifdef ESP8266
// #include <ext_printf.h> // Needed for "%.2f" like formats when using our own stripped Arduino
// #endif

// #include "../Helpers/_Plugin_SensorTypeHelper.h"

// -V::569

unsigned int count_newlines(const String& str)
{
  unsigned int count     = 0;
  const size_t strlength = str.length();
  size_t pos             = 0;

  while (pos < strlength) {
    if (str[pos] == '\n') { ++count; }
    ++pos;
  }
  return count;
}

String concat(const __FlashStringHelper *str, const String& val) {
  String res;

  reserve_special(res, strlen_P((PGM_P)str) + val.length());
  res.concat(str);
  res.concat(val);
  return res;
}

String concat(const __FlashStringHelper *str, const __FlashStringHelper *val) { return concat(str, String(val)); }

String concat(const __FlashStringHelper *str, const char*val) {
  String res;

  res  = str;
  res += val;
  return res;
}

String concat(const __FlashStringHelper *str, int val)           { return concat(str, String(val)); }

String concat(const __FlashStringHelper *str, const char& c)     { return concat(String(str), c); }

String concat(const __FlashStringHelper *str, const float& val)  { return concat(str, toString(val)); }

String concat(const __FlashStringHelper *str, const double& val) { return concat(str, doubleToString(val)); }

#if defined(ESP32) && !defined(__riscv)

String concat(const __FlashStringHelper *str, const int32_t& val) { return concat(str, String(val)); }

#endif // if defined(ESP32) && !defined(__riscv)

String concat(const __FlashStringHelper *str, const uint32_t& val) { return concat(str, String(val)); }

#if defined(ESP32) && !defined(__riscv)

String concat(const __FlashStringHelper *str, const size_t& val) { return concat(str, String(val)); }

#endif // if defined(ESP32) && !defined(__riscv)

String concat(const char& c, const __FlashStringHelper *val) { return concat(String(c), val); }

String concat(int i, const __FlashStringHelper *val)         { return concat(String(i), val); }

String concat(uint32_t i, const __FlashStringHelper *val)    { return concat(String(i), val); }

String concat(const String& str, const __FlashStringHelper *val)
{
  String res;

  reserve_special(res, str.length() + strlen_P((PGM_P)val));
  res.concat(str);
  res.concat(val);
  return res;
}

String concat(const String& str, const String& val)
{
  String res;

  reserve_special(res, str.length() + val.length());
  res.concat(str);
  res.concat(val);

  return res;
}

String concat(const String& str, const char*val)
{
  String res;

  reserve_special(res, str.length() + strlen_P((PGM_P)val));
  res.concat(str);
  res.concat(val);
  return res;
}

String concat(const String& val, const char& c)
{
  String res;

  res  = val;
  res += c;
  return res;
}

String concat(String&& val, const char& c)
{
  String res(std::move(val));

  res += c;
  return res;
}

String concat(String&& str, const __FlashStringHelper *val)
{
  String res(std::move(str));

  res += val;
  return res;
}

String concat(const __FlashStringHelper *str, String&& val)
{
  String res;

  res += str;
  res += std::move(val);
  return res;
}

String concat(const char& str, const String& val)
{
  String res(str);

  reserve_special(res, res.length() + val.length());
  res.concat(val);
  return res;
}

bool remove(String& str, const String& toRemove)
{
  const size_t origSize = str.length();

  str.replace(toRemove, EMPTY_STRING);
  return origSize > str.length();
}

bool remove(String& str, const __FlashStringHelper *toRemove)    { return remove(str, String(toRemove)); }

bool remove(String& str, const char& toRemove)                   { return remove(str, String(toRemove)); }

bool removeSpace(String& str)                                    { return remove(str, ' '); }

bool equals(const String& str, const __FlashStringHelper *f_str) { return str.equals(String(f_str)); }

bool equals(const String& str, const char& c)                    { return str.length() == 1 && str[0] == c; }

void move_special(String& dest, String&& source)                 { move_special(dest, std::move(source), 64); }

void move_special(String& dest, String&& source, size_t strLengthThreshold) {
  // Only try to store larger strings here as those tend to be kept for a longer period.
  if ((source.length() >= strLengthThreshold)
#ifdef USE_SECOND_HEAP
      && mmu_is_dram(&(source[0]))
#endif
      ) {
    // The string was not allocated on the 2nd heap, so copy instead of move
    if (!reserve_special(dest, source.length())) {
      // Could not allocate on 2nd heap or PSRAM, so just move existing string
      dest = std::move(source);
      return;
    }
  }

  // Try to avoid keeping reserved memory on empty strings
  // So just copy the data, not move
  dest = source;
  free_string(source);
}

String move_special(String&& source) { return move_special(std::move(source), 64); }

String move_special(String&& source, size_t strLengthThreshold) {
  String dest;

  move_special(dest, std::move(source), strLengthThreshold);
  return dest;
}

bool reserve_special(String& str, size_t size)                            { return String_reserve_special(str, size); }

bool reserve_special(String& str, size_t size, size_t strLengthThreshold) { return String_reserve_special(str, size, strLengthThreshold); }

void free_string(String& str) {
  // This is a call specifically tailored to what is done in:
  //  void String::move(String &rhs)

#if defined(ESP32) || defined(CORE_POST_3_0_0)

  // Use current implementation of String::copy as this
  // invalidates and thus deallocates current buffer
  //  str = (const char*)nullptr;
  str = String(); // No idea why this is needed, without it, some ESP32's may bootloop
#else // if defined(ESP32) || defined(CORE_POST_3_0_0)
  str = String();
#endif // if defined(ESP32) || defined(CORE_POST_3_0_0)
}

/********************************************************************************************\
   Format string using vsnprintf
 \*********************************************************************************************/


enum class ExpectedArgType {
  TypeUnknown,
  TypeLiteral,
  TypeChar,
  TypeCharStr,
  TypeInt,
  TypeUnsigned,
  TypeBin,
  TypeHex_upper,
  TypeHex_lower,
  TypeDouble,
  TypePointer,

  Dot,
  Minus,
  Numerical

};

static ExpectedArgType getExpectedArgType(const char& c)
{
  switch (c)
  {
    case '%': return ExpectedArgType::TypeLiteral;
    case 'c': return ExpectedArgType::TypeChar;
    case 's': return ExpectedArgType::TypeCharStr;
    case 'i':
    case 'd': return ExpectedArgType::TypeInt;
    case 'u': return ExpectedArgType::TypeUnsigned;
    case 'b': return ExpectedArgType::TypeBin;
    case 'x': return ExpectedArgType::TypeHex_lower;
    case 'X': return ExpectedArgType::TypeHex_upper;
    case 'f': return ExpectedArgType::TypeDouble;
    case 'p': return ExpectedArgType::TypePointer;
    case '.': return ExpectedArgType::Dot;
    case '-': return ExpectedArgType::Minus;
  }

  if ((c >= '0') && (c <= '9')) {
    return ExpectedArgType::Numerical;
  }

  return ExpectedArgType::TypeUnknown;
}

// Limit the width and nr of decimals, as the format can also be set by the user.
# define STRFORMAT_MAX_WIDTH     255
# define STRFORMAT_MAX_DECIMALS  32

// Positive minLength: right-justify, prefix with prefixChar
// Negative minLength: left-justify, append spaces
static void applyMinimumLength(String& str, int minLength, char prefixChar)
{
  if (minLength < 0) {
    padToMinimumLength(str, -minLength, ' ');
  } else {
    prefixToMinimumLength(str, minLength, prefixChar);
  }
}

static ExpectedArgType parseArgType(const String& format_str, unsigned int& pos, char& prefixChar, int& minLength, int& nrDecimals)
{
  const auto format_str_length = format_str.length();

  if (pos >= format_str_length) { return ExpectedArgType::TypeUnknown; }

  if (format_str[pos] != '%') { return ExpectedArgType::TypeLiteral; }
  ++pos;

  if (pos >= format_str_length) { return ExpectedArgType::TypeUnknown; }

  minLength  = 0;
  nrDecimals = 0;
  prefixChar = '0';
  bool dotSeen   = false;
  bool minusSeen = false;

  bool done = false;

  ExpectedArgType argType = ExpectedArgType::TypeUnknown;

  while (pos < format_str_length && !done) {
    const char c = format_str[pos];
    argType = getExpectedArgType(c);

    switch (argType)
    {
      case ExpectedArgType::Dot:

        if (dotSeen) { return ExpectedArgType::TypeUnknown; }
        dotSeen = true;

        if (minusSeen) {
          minLength *= -1;
          minusSeen  = false;
        }
        break;
      case ExpectedArgType::Minus:
        minusSeen = true;
        break;
      case ExpectedArgType::Numerical:

        if (dotSeen) { nrDecimals = std::min(nrDecimals * 10 + (c - '0'), STRFORMAT_MAX_DECIMALS); }
        else { minLength = std::min(minLength * 10 + (c - '0'), STRFORMAT_MAX_WIDTH); }
        break;

      default:

        if (argType == ExpectedArgType::TypeDouble) {
          if (!dotSeen) { nrDecimals = 2; }
        }

        if (argType == ExpectedArgType::TypeCharStr) { prefixChar = ' '; }
        done = true;
        break;
    }

    if (!done) { ++pos; }
  }

  if (done) {
    if (minusSeen && !dotSeen) { // A minus sign after the dot has no meaning
      if (minLength > 0) { minLength *= -1; }
    }

    return argType;
  }

  return ExpectedArgType::TypeUnknown;
}
#if FEATURE_STRING_VARIABLES
String strformat(const String& format, ...)
{
  String res;
  const auto   format_str_length = format.length();

  res.reserve(format_str_length); // Best guess right now.

  va_list args;
  va_start(args, format);         // variable args start after parameter 'format'

  for (unsigned int pos = 0; pos < format_str_length && pos >= 0; ++pos)
  {
    char prefixChar('0');
    int  minLength{};
    int  nrDecimals{};

    const auto argType = parseArgType(format, pos, prefixChar, minLength, nrDecimals);

    switch (argType)
    {
      case ExpectedArgType::TypeLiteral:
      {
        const char c = format[pos];

        if (c != '\0') {
          res += c;
        }
        continue;
      }
      case ExpectedArgType::TypeChar:
        res += static_cast<char>(va_arg(args, int));
        continue;
      case ExpectedArgType::TypeCharStr:
      {
        String val_str(va_arg(args, const char *));
        applyMinimumLength(val_str, minLength, prefixChar);
        res += val_str;
        continue;
      }
      case ExpectedArgType::TypeInt:
      {
        String val_str(va_arg(args, int));
        applyMinimumLength(val_str, minLength, prefixChar);
        res += val_str;
        continue;
      }
      case ExpectedArgType::TypeUnsigned:
      case ExpectedArgType::TypeBin:
      case ExpectedArgType::TypeHex_lower:
      case ExpectedArgType::TypeHex_upper:
      {
        const unsigned char base =
          (argType == ExpectedArgType::TypeBin) ? BIN :
          (argType == ExpectedArgType::TypeUnsigned) ? DEC :
          HEX;

        String val_str(va_arg(args, unsigned int), base);
        applyMinimumLength(val_str, minLength, prefixChar);

        if (argType == ExpectedArgType::TypeHex_upper) { val_str.toUpperCase(); }
        res += val_str;
        continue;
      }
      case ExpectedArgType::TypeDouble:
      {
        String val_str(doubleToString(va_arg(args, double), nrDecimals));

        if (nrDecimals > 0) { minLength += (minLength < 0) ? -(nrDecimals + 1) : (nrDecimals + 1); }
        applyMinimumLength(val_str, minLength, prefixChar);
        res += val_str;
        continue;
      }

      default:
        continue;
    }
  }

  va_end(args);

  return res;
}
#endif

String strformat(const __FlashStringHelper *format, ...)
{
  String res;
  const String format_str(format);
  const auto   format_str_length = format_str.length();

  res.reserve(format_str_length); // Best guess right now.

  va_list args;
  va_start(args, format);         // variable args start after parameter 'format'

  for (unsigned int pos = 0; pos < format_str_length && pos >= 0; ++pos)
  {
    char prefixChar('0');
    int  minLength{};
    int  nrDecimals{};

    const auto argType = parseArgType(format_str, pos, prefixChar, minLength, nrDecimals);

    switch (argType)
    {
      case ExpectedArgType::TypeLiteral:
      {
        const char c = format_str[pos];

        if (c != '\0') {
          res += c;
        }
        continue;
      }
      case ExpectedArgType::TypeChar:
        res += static_cast<char>(va_arg(args, int));
        continue;
      case ExpectedArgType::TypeCharStr:
      {
        String val_str(va_arg(args, const char *));
        applyMinimumLength(val_str, minLength, prefixChar);
        res += val_str;
        continue;
      }
      case ExpectedArgType::TypeInt:
      {
        String val_str(va_arg(args, int));
        applyMinimumLength(val_str, minLength, prefixChar);
        res += val_str;
        continue;
      }
      case ExpectedArgType::TypeUnsigned:
      case ExpectedArgType::TypeBin:
      case ExpectedArgType::TypeHex_lower:
      case ExpectedArgType::TypeHex_upper:
      {
        const unsigned char base =
          (argType == ExpectedArgType::TypeBin) ? BIN :
          (argType == ExpectedArgType::TypeUnsigned) ? DEC :
          HEX;

        String val_str(va_arg(args, unsigned int), base);
        applyMinimumLength(val_str, minLength, prefixChar);

        if (argType == ExpectedArgType::TypeHex_upper) { val_str.toUpperCase(); }
        res += val_str;
        continue;
      }
      case ExpectedArgType::TypeDouble:
      {
        String val_str(doubleToString(va_arg(args, double), nrDecimals));

        if (nrDecimals > 0) { minLength += (minLength < 0) ? -(nrDecimals + 1) : (nrDecimals + 1); }
        applyMinimumLength(val_str, minLength, prefixChar);
        res += val_str;
        continue;
      }

      default:
        continue;
    }
  }

  va_end(args);

  return res;


  /*
  // FIXME TD-er: can't call a single function to process the variadic arguments from different call signatures.
  // For example with flash string and String as format.
  // Does not work, maybe try this later: https://stackoverflow.com/a/75157587/8708166
     va_list arg;

     va_start(arg, format); // variable args start after parameter 'format'
     String res = do_strformat(format, arg);
     va_end(arg);
     return res;
   */
}

/********************************************************************************************\
   Convert a char string to IP uint8_t array
 \*********************************************************************************************/
bool isIP(const String& string) {
  IPAddress tmpip;

  return tmpip.fromString(string);
}

bool str2ip(const String& string, uint8_t *IP) { return str2ip(string.c_str(), IP); }

bool str2ip(const char *string, uint8_t *IP)
{
  IPAddress tmpip; // Default constructor => set to 0.0.0.0

  if ((*string == 0) || tmpip.fromString(string)) {
    // Eiher empty string or a valid IP addres, so copy value.
    for (uint8_t i = 0; i < 4; ++i) {
      IP[i] = tmpip[i];
    }
    return true;
  }
  return false;
}

String formatIP(const IPAddress& ip, bool includeZone) {
#ifdef ESP8266
# if defined(ARDUINO_ESP8266_RELEASE_2_3_0)
  IPAddress tmp(ip);
  return tmp.toString();
# else // if defined(ARDUINO_ESP8266_RELEASE_2_3_0)
  return ip.toString();
# endif // if defined(ARDUINO_ESP8266_RELEASE_2_3_0)
#endif // ifdef ESP8266
#ifdef ESP32

  /*
   #if LWIP_IPV6
     if (ip.isAny()) {
      IPAddress tmp;
      tmp.setV4();
      return tmp.toString();
     }
   #endif
   */
# if FEATURE_USE_IPV6
  return ip.toString(includeZone);
# else
  return ip.toString();
# endif // if FEATURE_USE_IPV6
#endif // ifdef ESP32
}

const __FlashStringHelper* boolToString(bool value) { return value ? F("true") : F("false"); }

/*********************************************************************************************\
   Typical string replace functions.
\*********************************************************************************************/
void                       removeExtraNewLine(String& line) {
  while (line.endsWith(F("\r\n\r\n"))) {
    line.remove(line.length() - 2);
  }
}

void          removeChar(String& line, char character) { line.replace(String(character), EMPTY_STRING); }

void          addNewLine(String& line)                 { line += F("\r\n"); }

static size_t UTF8_charLength(uint8_t firstByte) {
  if (firstByte <= 0x7f) {
    return 1;
  }

  // First Byte  Second Byte Third Byte  Fourth Byte
  // [0x00,0x7F]
  // [0xC2,0xDF] [0x80,0xBF]
  // 0xE0        [0xA0,0xBF] [0x80,0xBF]
  // [0xE1,0xEC] [0x80,0xBF] [0x80,0xBF]
  // 0xED        [0x80,0x9F] [0x80,0xBF]
  // [0xEE,0xEF] [0x80,0xBF] [0x80,0xBF]
  // 0xF0        [0x90,0xBF] [0x80,0xBF] [0x80,0xBF]
  // [0xF1,0xF3] [0x80,0xBF] [0x80,0xBF] [0x80,0xBF]
  // 0xF4        [0x80,0x8F] [0x80,0xBF] [0x80,0xBF]
  // See: https://lemire.me/blog/2018/05/09/how-quickly-can-you-check-that-a-string-is-valid-unicode-utf-8/

  size_t charLength = 2;

  if (firstByte > 0xEF) {
    charLength = 4;
  } else if (firstByte > 0xDF) {
    charLength = 3;
  }
  return charLength;
}

void replaceUnicodeByChar(String& line, char replChar) {
  size_t pos = 0;

  while (pos < line.length()) {
    const size_t charLength = UTF8_charLength((uint8_t)line[pos]);

    if (charLength > 1) {
      // Is unicode char in UTF-8 format
      // Need to find how many characters we need to replace.
      const size_t charsLeft = line.length() - pos;

      if (charsLeft >= charLength) {
        line.replace(line.substring(pos, pos + charLength), String(replChar));
      }
    }
    ++pos;
  }
}

void padToMinimumLength(String& line, uint32_t minimumLength, char padChar)
{
  if ((minimumLength == 0) || (line.length() >= minimumLength)) {                                                             return; }

  if (!line.reserve(minimumLength)) { return; } // Not enough memory, would never reach the minimum length

  while (line.length() < minimumLength) { line += padChar;
  }
}

void prefixToMinimumLength(String& line, uint32_t minimumLength, char prefixChar)
{
  if ((minimumLength == 0) || (line.length() >= minimumLength)) {                                                             return; }

  String prefix;
  padToMinimumLength(prefix, minimumLength - line.length(), prefixChar);
  line = prefix + line;
}

/*********************************************************************************************\
   Format a value to the set number of decimals
\*********************************************************************************************/
String doFormatUserVar(struct EventStruct *event, uint8_t rel_index, bool mustCheck, bool& isvalid) {
  if (event == nullptr) { return EMPTY_STRING; }
  START_TIMER;
  isvalid = true;

  const deviceIndex_t DeviceIndex = getDeviceIndex_from_TaskIndex(event->TaskIndex);

  if (!validDeviceIndex(DeviceIndex)) {
    isvalid = false;
    return EMPTY_STRING;
  }

  if (Device[DeviceIndex].HasFormatUserVar) {
    // First try to format using the plugin specific formatting.
    String result;
    EventStruct tempEvent;
    tempEvent.deep_copy(event);
    tempEvent.idx = rel_index;
    PluginCall(PLUGIN_FORMAT_USERVAR, &tempEvent, result);

    if (result.length() > 0) {
      return result;
    }
  }

  // Spent upto 400 usec till here
  const uint8_t valueCount      = getValueCountForTask(event->TaskIndex);
  const Sensor_VType sensorType = event->getSensorType();

  if (valueCount <= rel_index) {
    isvalid = false;

    #ifndef BUILD_NO_DEBUG

    if (loglevelActiveFor(LOG_LEVEL_ERROR)) {
      addLogMove(LOG_LEVEL_ERROR, strformat(
                   F("No sensor value for TaskIndex: %d varnumber: %d type: %s"),
                   event->TaskIndex + 1,
                   rel_index + 1,
                   String(getSensorTypeLabel(sensorType)).c_str()));
    }
    #endif // ifndef BUILD_NO_DEBUG
    return EMPTY_STRING;
  }

  if (sensorType == Sensor_VType::SENSOR_TYPE_STRING) {
    return event->String2;
  }

  uint8_t nrDecimals = 0;

  if (Device[DeviceIndex].configurableDecimals()) {
    nrDecimals = Cache.getTaskDeviceValueDecimals(event->TaskIndex, rel_index);
  }

  if (mustCheck) {
    if (!UserVar.isValid(event->TaskIndex, rel_index, sensorType)) {
      isvalid = false;
#ifndef BUILD_NO_DEBUG

      if (loglevelActiveFor(LOG_LEVEL_DEBUG)) {
        addLogMove(LOG_LEVEL_DEBUG, strformat(
                     F("Invalid float value for TaskIndex: %d varnumber: %d"),
                     event->TaskIndex + 1,
                     rel_index + 1));
      }
#endif // ifndef BUILD_NO_DEBUG
      const float f{};
      return toString(f, nrDecimals);
    }
  }
  String res =  UserVar.getAsString(event->TaskIndex, rel_index, sensorType, nrDecimals);
  STOP_TIMER(FORMAT_USER_VAR);
  return res;
}

String formatUserVarNoCheck(taskIndex_t TaskIndex, uint8_t rel_index) {
  bool isvalid;

  // FIXME TD-er: calls to this function cannot handle Sensor_VType::SENSOR_TYPE_STRING
  struct EventStruct TempEvent(TaskIndex);

  return doFormatUserVar(&TempEvent, rel_index, false, isvalid);
}

String formatUserVar(taskIndex_t TaskIndex, uint8_t rel_index, bool& isvalid) {
  // FIXME TD-er: calls to this function cannot handle Sensor_VType::SENSOR_TYPE_STRING
  struct EventStruct TempEvent(TaskIndex);

  return doFormatUserVar(&TempEvent, rel_index, true, isvalid);
}

String formatUserVarNoCheck(struct EventStruct *event, uint8_t rel_index)
{
  bool isvalid;

  return doFormatUserVar(event, rel_index, false, isvalid);
}

String formatUserVar(struct EventStruct *event, uint8_t rel_index, bool& isvalid) { return doFormatUserVar(event, rel_index, true, isvalid); }

#if FEATURE_STRING_VARIABLES

String formatUserVarForPresentation(struct EventStruct *event,
                                    taskVarIndex_t      varNr,
                                    bool              & hasPresentation,
                                    const String      & value,
                                    const deviceIndex_t DeviceIndex,
                                    String              valueName) {
  const taskIndex_t taskIndex = event->TaskIndex;
  String formula              = Cache.getTaskDeviceFormula(taskIndex, varNr);

  hasPresentation = Cache.hasFormula(taskIndex, varNr)
                    && formula.startsWith(F(TASK_VALUE_PRESENTATION_PREFIX_STRING));

  if (hasPresentation) {
    formula.remove(0, 1);
    formula.replace(F("%value%"), value);

    if (Cache.hasFormula_with_prevValue(taskIndex, varNr)) {
      event->sensorType = Device[DeviceIndex].VType;
      String dummy;
      PluginCall(PLUGIN_GET_DEVICEVTYPE, event, dummy);
      const String prev_str = UserVar.getPreviousValue(taskIndex, varNr, event->sensorType);
      formula.replace(F("%pvalue%"), prev_str.isEmpty() ? value : prev_str);
    }
    formula = parseTemplate(formula);
    return formula;
  } else {
    String taskName = getTaskDeviceName(taskIndex);
    taskName.toLowerCase();

    if (valueName.isEmpty() && validTaskVarIndex(varNr)) {
      valueName = getTaskValueName(taskIndex, varNr);
    }
    valueName.toLowerCase();
    String presentation = getCustomStringVar(strformat(F(TASK_VALUE_PRESENTATION_PREFIX_TEMPLATE), taskName.c_str(), valueName.c_str()));

    if (!presentation.isEmpty()) {
      stripEscapeCharacters(presentation);
      presentation.replace(F("%value%"), value);
      presentation = parseTemplate(presentation);
    }
    hasPresentation = !presentation.isEmpty();
    return presentation;
  }
  return EMPTY_STRING;
}

#endif // if FEATURE_STRING_VARIABLES

String get_formatted_Controller_number(cpluginID_t cpluginID) {
  if (!validCPluginID(cpluginID)) {
    return F("C---");
  }
  return strformat(F("C%03d"), cpluginID);
}

String get_formatted_Plugin_number(pluginID_t pluginID) { return pluginID.toDisplayString(); }

String formatIntLeadingZeroes(int value, int nrDigits)
{
  String res(value);

  prefixToMinimumLength(res, nrDigits, '0');
  return res;
}

String formatIntLeadingZeroes(const String& value, int nrDigits)
{
  String res(value);

  prefixToMinimumLength(res, nrDigits, '0');
  return res;
}

/*********************************************************************************************\
   Wrap a string with given pre- and postfix string.
\*********************************************************************************************/
String wrap_braces(const String& string) { return wrap_String(string, '(', ')'); }

String wrap_String(const String& string, char wrap) {
  if (stringWrappedWithChar(string, wrap)) { return string; }
  return wrap_String(string, wrap, wrap);
}

String wrap_String(const String& string, char char1, char char2) { return strformat(F("%c%s%c"), char1, string.c_str(), char2); }

String wrapIfContains(const String& value, char contains, char wrap) {
  if (value.indexOf(contains) != -1) {
    return wrap_String(value, wrap, wrap);
  }
  return value;
}

String wrapWithQuotes(const String& text) {
  if (isWrappedWithQuotes(text)) {
    return text;
  }

  // Try to find unused quote char and wrap
  char quotechar = '_';

  if (!findUnusedQuoteChar(text, quotechar)) {
    if (loglevelActiveFor(LOG_LEVEL_ERROR)) {
      addLogMove(LOG_LEVEL_ERROR, strformat(
                   F("No unused quote to wrap: _%s_"),
                   text.c_str()));
    }
  }
  return wrap_String(text, quotechar);
}

String wrapWithQuotesIfContainsParameterSeparatorChar(const String& text) {
  if (isWrappedWithQuotes(text)) {
    return text;
  }

  if (stringContainsSeparatorChar(text)) {
    return wrapWithQuotes(text);
  }
  return text;
}

/*********************************************************************************************\
   Strip wrapping chars (e.g. quotes)
\*********************************************************************************************/
static String stripWrappingChar(const String& text, char wrappingChar) {
  const unsigned int length = text.length();

  if ((length >= 2) && stringWrappedWithChar(text, wrappingChar)) {
    return move_special(text.substring(1, length - 1));
  }
  return text;
}

bool stringWrappedWithChar(const String& text, char wrappingChar) {
  const unsigned int length = text.length();

  if (length < 2) { return false; }
  return (text.charAt(0) == wrappingChar) &&
         (text.charAt(length - 1) == wrappingChar);
}

bool isQuoteChar(char c) { return c == '\'' || c == '"' || c == '`'; }

bool findUnusedQuoteChar(const String& text, char& quotechar) {
  quotechar = '_';

  if (text.indexOf('\'') == -1) { quotechar = '\''; }
  else if (text.indexOf('"') == -1) { quotechar = '"'; }
  else if (text.indexOf('`') == -1) { quotechar = '`'; }

  return isQuoteChar(quotechar);
}

bool isParameterSeparatorChar(char c)                { return c == ',' || c == ' '; }

bool stringContainsSeparatorChar(const String& text) { return text.indexOf(',') != -1 || text.indexOf(' ') != -1; }

bool isWrappedWithQuotes(const String& text) {
  if (text.length() < 2) {
    return false;
  }
  const char quoteChar = text[0];
  return isQuoteChar(quoteChar) && stringWrappedWithChar(text, quoteChar);
}

String stripQuotes(const String& text) {
  if (text.length() >= 2) {
    char c = text.charAt(0);

    if (isQuoteChar(c)) {
      return stripWrappingChar(text, c);
    }
  }
  return text;
}

bool safe_strncpy(char                      *dest,
                  const __FlashStringHelper *source,
                  size_t                     max_size) { return safe_strncpy(dest, String(source), max_size); }

bool safe_strncpy(char *dest, const String& source, size_t max_size) { return safe_strncpy(dest, source.c_str(), max_size); }

bool safe_strncpy(char *dest, const char *source, size_t max_size) {
  if (max_size < 1) { return false; }

  if (dest == nullptr) { return false; }

  if (source == nullptr) { return false; }
  bool result = true;

  memset(dest, 0, max_size);
  size_t str_length = strlen_P(source);

  if (str_length >= max_size) {
    str_length = max_size;
    result     = false;
  }
  strncpy_P(dest, source, str_length);
  dest[max_size - 1] = 0;
  return result;
}

// Convert a string to lower case and replace spaces with underscores.
String to_internal_string(const String& input, char replaceSpace) {
  // Do not set to 2nd heap as it is only used temporarily so prefer speed over mem usage
  String result = input;

  result.trim();
  result.toLowerCase();
  result.replace(' ', replaceSpace);
  return result;
}

/*********************************************************************************************\
   Format an object value pair for use in JSON.
\*********************************************************************************************/
static bool is_json_formatted(const String& value)
{
  const size_t val_length = value.length();

  if (val_length > 2) {
    // Check for JSON objects or arrays
    const char firstchar = value[0];
    const char lastchar  = value[val_length - 1];

    if (((firstchar == '[') && (lastchar == ']')) ||
        ((firstchar == '{') && (lastchar == '}')))
    {
      return true;
    }
  }
  return false;
}

String to_json_value(const String& value, bool wrapInQuotes) {
  if (value.isEmpty()) {
    // Empty string
    return F("\"\"");
  }

  if (is_json_formatted(value)) {
    if (!wrapInQuotes) { return value; }
  }

  if (wrapInQuotes || mustConsiderAsJSONString(value)) {
    // Is not a numerical value, or BIN/HEX notation, thus wrap with quotes

    // First we check for not allowed special characters.

    // Most frequently found in a string
    const bool backslash_or_doubleQuote_found =
      value.indexOf('\\') != -1 ||
      value.indexOf('"') != -1;

    const size_t val_length = value.length();

    for (size_t i = 0; i < val_length; ++i) {
      const char c = value[i];

      // Special characters not allowed in JSON:
      if (backslash_or_doubleQuote_found ||
          ((c >= '\b') && (c <= '\r'))

          /*
                    c == '\b'|| //  \b  Backspace (ascii code 08)
                    c == '\t'|| //  \t  Tab
                    c == '\n'|| //  \n  New line
                    c == '\f'|| //  \f  Form feed (ascii code 0C)
                    c == '\r'|| //  \r  Carriage return
           */
          ) {
        // Must replace characters, so make a deepcopy
        String tmpValue = stripWrappingChar(value, '"');
        tmpValue.replace('\b',    '^');       //  \b  Backspace (ascii code 08)
        tmpValue.replace('\t',    ' ');       //  \t  Tab
        tmpValue.replace('\n',    '^');       //  \n  New line
        tmpValue.replace('\f',    '^');       //  \f  Form feed (ascii code 0C)
        tmpValue.replace('\r',    '^');       //  \r  Carriage return
        tmpValue.replace('\\',    '^');       //  Backslash
        tmpValue.replace(F("\""), F("\\\"")); //  Double quote
        return wrap_String(tmpValue, '"');
      }
    }
    return wrap_String(value, '"');
  }

  // It is a numerical
  return value;
}

/*********************************************************************************************\
   Parse a string and get the xth command or parameter
   IndexFind = 1 => command.
    // FIXME TD-er: parseString* should use index starting at 0.
\*********************************************************************************************/
String parseString(const char *string, uint8_t indexFind, char separator, bool trimResult) {
  return parseString(String(string), indexFind, separator, trimResult);
}

String parseString(const String& string, uint8_t indexFind, char separator, bool trimResult) {
  String result = parseStringKeepCase(string, indexFind, separator, trimResult);

  result.toLowerCase();
  return result;
}

String parseStringKeepCaseNoTrim(const String& string, uint8_t indexFind, char separator) {
  return parseStringKeepCase(string, indexFind, separator, false);
}

String parseStringKeepCase(const String& string, uint8_t indexFind, char separator, bool trimResult) {
  String result;

  if (!GetArgv(string.c_str(), result, indexFind, separator)) {
    return String();
  }

  if (trimResult) {
    result.trim();
  }
  result = stripQuotes(result);
  return result;
}

String parseStringToEnd(const String& string, uint8_t indexFind, char separator, bool trimResult) {
  String result = parseStringToEndKeepCase(string, indexFind, separator, trimResult);

  result.toLowerCase();
  return result;
}

String parseStringToEndKeepCaseNoTrim(const String& string, uint8_t indexFind, char separator) {
  return parseStringToEndKeepCase(string, indexFind, separator, false);
}

static bool GetArgvBeginEnd(const char        *string,
                            const size_t     & string_len,
                            const unsigned int argc,
                            int              & pos_begin,
                            int              & pos_end,
                            unsigned int     & string_pos,
                            unsigned int     & argc_pos,
                            char               separator)
{
  pos_begin = -1;
  pos_end   = -1;

  if (string == nullptr) {
    return false;
  }
  bool parenthesis          = false;
  char matching_parenthesis = '"';

  while (string_pos < string_len)
  {
    char c, d; // c = current char, d = next char (if available)
    c = string[string_pos];
    d = 0;

    if ((string_pos + 1) < string_len) {
      d = string[string_pos + 1];
    }

    if  (!parenthesis && (((c == ' ') && (d == ' ')) ||
                          ((c == separator) && (d == ' ')))) {
      // Consider multiple consecutive spaces as one.
    }
    else
    {
      // Found the start of the new argument.
      if ((pos_begin == -1) && !parenthesis && !((c == separator) || isParameterSeparatorChar(c))) {
        pos_begin = string_pos;
        pos_end   = string_pos;
      }

      if (pos_end != -1) {
        ++pos_end;
      }

      // Check if we're in a set of parenthesis (any quote char or [])
      if (!parenthesis && (isQuoteChar(c) || (c == '['))) {
        parenthesis          = true;
        matching_parenthesis = c;

        if (c == '[') {
          matching_parenthesis = ']';
        }
      } else if (parenthesis && (c == matching_parenthesis)) {
        parenthesis = false;
      }

      bool endOfWord = !parenthesis && (isParameterSeparatorChar(d) || (d == separator) || (d == 0));

      if (endOfWord && (d == ' ') && (separator != ' ')) {
        // Spaces before a separator belong to that separator, so don't count these as an extra (empty) argument
        size_t next = string_pos + 1;

        while (next < string_len && string[next] == ' ') { ++next; }

        endOfWord = (next >= string_len) || (string[next] != separator);
      }

      if (endOfWord)
      {
        argc_pos++;

        if (argc_pos == argc)
        {
          string_pos++;
          return true;
        }

        // new Argument separator found
        pos_begin = -1;
        pos_end   = -1;
      }
    }
    string_pos++;
  }
  return false;
}

String parseStringToEndKeepCase(const String& string, uint8_t indexFind, char separator, bool trimResult) {
  // Loop over the arguments to find the first and last pos of the arguments.
  int pos_begin = string.length();
  int pos_end   = pos_begin;
  int tmppos_begin, tmppos_end = -1;
  uint8_t nextArgument = indexFind;
  bool    hasArgument  = false;


  unsigned int string_pos = 0, argc_pos = 0;
  const char  *string_c_str = string.c_str();

  while (GetArgvBeginEnd(string_c_str,
                         string.length(),
                         nextArgument,
                         tmppos_begin,
                         tmppos_end,
                         string_pos,
                         argc_pos,
                         separator))
  {
    hasArgument = true;

    if ((tmppos_begin < pos_begin) && (tmppos_begin >= 0)) {
      pos_begin = tmppos_begin;
    }

    if ((tmppos_end >= 0)) {
      pos_end = tmppos_end;
    }
    ++nextArgument;
  }

  if (!hasArgument || (pos_begin < 0) || (pos_begin == pos_end)) {
    return EMPTY_STRING;
  }

  String result;
  move_special(result, string.substring(pos_begin, pos_end));

  if (trimResult) {
    result.trim();
  }
  return stripQuotes(result);
}

String tolerantParseStringKeepCase(const char *string,
                                   uint8_t     indexFind,
                                   char        separator,
                                   bool        trimResult)
{
  return tolerantParseStringKeepCase(String(string), indexFind, separator, trimResult);
}

String tolerantParseStringKeepCase(const String& string, uint8_t indexFind, char separator, bool trimResult)
{
  if (Settings.TolerantLastArgParse()) {
    return parseStringToEndKeepCase(string, indexFind, separator, trimResult);
  }
  return parseStringKeepCase(string, indexFind, separator, trimResult);
}

/*****************************************************************************
 * handles: 0xXX,text,0xXX," more text ",0xXX starting from index 2 (1-based)
 ****************************************************************************/
String parseHexTextString(const String& argument, int index) {
  String result;

  result.reserve(argument.length()); // longer than needed, most likely

  // Ignore these characters when used as hex-byte separators (0x01ab 23-cd:45 -> 0x01,0xab,0x23,0xcd,0x45)
  const String skipChars = F(" -:,.;");
  int i                  = index;
  String arg             = parseStringKeepCase(argument, i, ',', false);

  while (!arg.isEmpty()) {
    if ((arg.startsWith(F("0x")) || arg.startsWith(F("0X")))) {
      size_t j = 2;

      while (j < arg.length()) {
        int32_t hex = -1;

        if (validIntFromString(concat(F("0x"), arg.substring(j, j + 2)), hex) && (hex > 0) && (hex < 256)) {
          result += char(hex);
        }
        j += 2;
        int c = skipChars.indexOf(arg.substring(j, j + 1));

        while (j < arg.length() && c > -1) {
          j++;
          c = skipChars.indexOf(arg.substring(j, j + 1));
        }
      }
    } else {
      result += arg;
    }
    i++;
    arg = parseStringKeepCase(argument, i, ',', false);
  }

  return result;
}

/*****************************************************************************
 * handles: 0xXX,text,0xXX," more text ",0xXX starting from index 2 (1-based)
 ****************************************************************************/
std::vector<uint8_t>parseHexTextData(const String& argument, int index) {
  std::vector<uint8_t> result;

  // Ignore these characters when used as hex-byte separators (0x01ab 23-cd:45 -> 0x01,0xab,0x23,0xcd,0x45)
  const String skipChars = F(" -:,.;");

  result.reserve(argument.length() / 2); // longer than needed, most likely

  int i      = index;
  String arg = parseStringKeepCase(argument, i, ',', false);

  while (!arg.isEmpty()) {
    if ((arg.startsWith(F("0x")) || arg.startsWith(F("0X")))) {
      size_t j = 2;

      while (j < arg.length()) {
        int32_t hex = -1;

        if (validIntFromString(concat(F("0x"), arg.substring(j, j + 2)), hex) && (hex > -1) && (hex < 256)) {
          result.push_back(char(hex));
        }
        j += 2;

        // Skip characters we need to ignore
        while ((j < arg.length()) && (skipChars.indexOf(arg[j]) != -1)) {
          ++j;
        }
      }
    } else {
      for (size_t s = 0; s < arg.length(); s++) {
        result.push_back(arg[s]);
      }
    }
    i++;
    arg = parseStringKeepCase(argument, i, ',', false);
  }

  return result;
}

/*********************************************************************************************\
   GetTextIndexed: Get text from large PROGMEM stored string
   Items are separated by a '|'
   Code (c) Tasmota:
   https://github.com/arendst/Tasmota/blob/293ae8064d753e6d38488b46d21cdc52a4a6e637/tasmota/tasmota_support/support.ino#L937
\*********************************************************************************************/
char* GetTextIndexed(char*destination, size_t destination_size, uint32_t index, const char*haystack)
{
  // Returns empty string if not found
  // Returns text of found
  char*write = destination;

  if (haystack != nullptr) {
    const char*read = haystack;
    index++;

    while (index--) {
      size_t size = destination_size - 1;
      write = destination;
      char ch = '.';

      while ((ch != '\0') && (ch != '|')) {
        ch = pgm_read_byte(read++);

        if (size && (ch != '|'))  {
          *write++ = ch;
          size--;
        }
      }

      if (0 == ch) {
        if (index) {
          write = destination;
        }
        break;
      }
    }
  }
  *write = '\0';
  return destination;
}

/*********************************************************************************************\
   GetCommandCode: Find string in large PROGMEM stored string
   Items are separated by a '|'
   Code (c) Tasmota:
   https://github.com/arendst/Tasmota/blob/293ae8064d753e6d38488b46d21cdc52a4a6e637/tasmota/tasmota_support/support.ino#L967
\*********************************************************************************************/
int GetCommandCode(char*destination, size_t destination_size, const char*needle, const char*haystack)
{
  // Returns -1 of not found
  // Returns index and command if found
  int result = -1;

  if (haystack == nullptr) {
    return result;
  }
  const char*read = haystack;
  char*write      = destination;

  while (true) {
    result++;
    size_t size = destination_size - 1;
    write = destination;
    char ch = '.';

    while ((ch != '\0') && (ch != '|')) {
      ch = pgm_read_byte(read++);

      if (size && (ch != '|'))  {
        *write++ = ch;
        size--;
      }
    }
    *write = '\0';

    if (!strcasecmp(needle, destination)) {
      break;
    }

    if (0 == ch) {
      result = -1;
      break;
    }
  }
  return result;
}

int GetCommandCode(const char*needle, const char*haystack)
{
  // Likely long enough to parse any command
  static char temp[32]{};

  temp[0] = '\0';
  return GetCommandCode(temp, sizeof(temp), needle, haystack);
}

// escapes special characters in strings for use in html-forms
bool htmlEscapeChar(char c, String& esc)
{
  const __FlashStringHelper *escaped = F("");

  switch (c)
  {
    case '&':  escaped = F("&amp;");
      break;
    case '\"': escaped = F("&quot;");
      break;
    case '\'': escaped = F("&#039;");
      break;
    case '<':  escaped = F("&lt;");
      break;
    case '>':  escaped = F("&gt;");
      break;
    case '/':  escaped = F("&#047;");
      break;
    default:
      return false;
  }

  esc = String(escaped);
  return true;
}

void htmlEscape(String& html, char c)
{
  String repl;

  if (htmlEscapeChar(c, repl)) {
    html.replace(String(c), repl);
  }
}

void htmlEscape(String& html)
{
  htmlEscape(html, '&');
  htmlEscape(html, '\"');
  htmlEscape(html, '\'');
  htmlEscape(html, '<');
  htmlEscape(html, '>');
  htmlEscape(html, '/');
}

void htmlStrongEscape(String& html)
{
  String escaped;

  escaped.reserve(html.length());

  for (unsigned i = 0; i < html.length(); ++i)
  {
    if (isAlphaNumeric(html[i]))
    {
      escaped += html[i];
    }
    else
    {
      escaped += strformat(F("&#%03d;"), static_cast<int>(html[i]));
    }
  }
  html = escaped;
}

// ********************************************************************************
// URNEncode char string to string object
// ********************************************************************************
String URLEncode(const String& msg)
{
  // Only used for temporary strings, so keep on default heap for speed
  #ifdef USE_SECOND_HEAP
  HeapSelectDram ephemeral;
  #endif
  String encodedMsg;

  const size_t msg_length = msg.length();

  encodedMsg.reserve(msg_length);

  for (size_t i = 0; i < msg_length; ++i) {
    const char ch = msg[i];

    if (isAlphaNumeric(ch)
        || ('-' == ch) || ('_' == ch)
        || ('.' == ch) || ('~' == ch)) {
      encodedMsg += ch;
    } else {
      encodedMsg += '%';
      appendHexChar(ch, encodedMsg);
    }
  }
  return encodedMsg;
}

bool repl(const __FlashStringHelper *key,
          const String             & val,
          String                   & s,
          bool                       useURLencode)
{
  const char c = pgm_read_byte(key);

  if (s.indexOf(c) != -1) {
    return repl(String(key), val, s, useURLencode);
  }
  return false;
}

bool repl(const __FlashStringHelper *key,
          const char                *val,
          String                   & s,
          bool                       useURLencode)
{
  const char c = pgm_read_byte(key);

  if (s.indexOf(c) != -1) {
    return repl(String(key), String(val), s, useURLencode);
  }
  return false;
}

bool repl(const __FlashStringHelper *key1,
          const __FlashStringHelper *key2,
          const char                *val,
          String                   & s,
          bool                       useURLencode)
{
  bool somethingReplaced = false;

  if (repl(key1, val, s, useURLencode)) { somethingReplaced = true; }

  if (repl(key2, val, s, useURLencode)) { somethingReplaced = true; }
  return somethingReplaced;
}

bool repl(const String& key, const String& val, String& s, bool useURLencode)
{
  if (s.indexOf(key) == -1) { return false; }

  if (useURLencode) {
    s.replace(key, URLEncode(val));
  } else {
    s.replace(key, val);
  }
  return true;
}

void parseSpecialCharacters(String& s, bool useURLencode)
{
  const bool no_accolades   = s.indexOf('{') == -1 || s.indexOf('}') == -1;
  const bool no_html_entity = s.indexOf('&') == -1 || s.indexOf(';') == -1;

  if (no_accolades && no_html_entity) {
    return; // Nothing to replace
  }
  {
    // Degree
    const char degree[3]   = { 0xc2, 0xb0, 0 };       // Unicode degree symbol
    const char degreeC[4]  = { 0xe2, 0x84, 0x83, 0 }; // Unicode degreeC symbol
    const char degree_C[4] = { 0xc2, 0xb0, 'C', 0 };  // Unicode degree symbol + captial C

    if (!no_accolades) { repl(F("{D}"),   degree,   s, useURLencode); }

    if (!no_html_entity) { repl(F("&deg;"), degree,   s, useURLencode); }
    repl(degreeC, degree_C, s, useURLencode);
  }

  // Degree symbol is often used on displays, so still support that one.
#ifndef BUILD_NO_SPECIAL_CHARACTERS_STRINGCONVERTER
  {
    // Angle quotes
    const char laquo[3] = { 0xc2, 0xab, 0 }; // Unicode left angle quotes symbol
    const char raquo[3] = { 0xc2, 0xbb, 0 }; // Unicode right angle quotes symbol
    repl(F("{<<}"), F("&laquo;"), laquo, s, useURLencode);
    repl(F("{>>}"), F("&raquo;"), raquo, s, useURLencode);
  }
  {
    // Greek letter Mu
    const char mu[3] = { 0xc2, 0xb5, 0 }; // Unicode greek letter mu
    repl(F("{u}"), F("&micro;"), mu, s, useURLencode);
  }
  {
    // Currency
    const char euro[4]  = { 0xe2, 0x82, 0xac, 0 }; // Unicode euro symbol
    const char yen[3]   = { 0xc2, 0xa5, 0 };       // Unicode yen symbol
    const char pound[3] = { 0xc2, 0xa3, 0 };       // Unicode pound symbol
    const char cent[3]  = { 0xc2, 0xa2, 0 };       // Unicode cent symbol
    repl(F("{E}"), F("&euro;"),  euro,  s, useURLencode);
    repl(F("{Y}"), F("&yen;"),   yen,   s, useURLencode);
    repl(F("{P}"), F("&pound;"), pound, s, useURLencode);
    repl(F("{c}"), F("&cent;"),  cent,  s, useURLencode);
  }
  {
    // Math symbols
    const char sup1[3]   = { 0xc2, 0xb9, 0 }; // Unicode sup1 symbol
    const char sup2[3]   = { 0xc2, 0xb2, 0 }; // Unicode sup2 symbol
    const char sup3[3]   = { 0xc2, 0xb3, 0 }; // Unicode sup3 symbol
    const char frac14[3] = { 0xc2, 0xbc, 0 }; // Unicode frac14 symbol
    const char frac12[3] = { 0xc2, 0xbd, 0 }; // Unicode frac12 symbol
    const char frac34[3] = { 0xc2, 0xbe, 0 }; // Unicode frac34 symbol
    const char plusmn[3] = { 0xc2, 0xb1, 0 }; // Unicode plusmn symbol
    const char times[3]  = { 0xc3, 0x97, 0 }; // Unicode times symbol
    const char divide[3] = { 0xc3, 0xb7, 0 }; // Unicode divide symbol
    repl(F("{^1}"),  F("&sup1;"),   sup1,   s, useURLencode);
    repl(F("{^2}"),  F("&sup2;"),   sup2,   s, useURLencode);
    repl(F("{^3}"),  F("&sup3;"),   sup3,   s, useURLencode);
    repl(F("{1_4}"), F("&frac14;"), frac14, s, useURLencode);
    repl(F("{1_2}"), F("&frac12;"), frac12, s, useURLencode);
    repl(F("{3_4}"), F("&frac34;"), frac34, s, useURLencode);
    repl(F("{+-}"),  F("&plusmn;"), plusmn, s, useURLencode);
    repl(F("{x}"),   F("&times;"),  times,  s, useURLencode);
    repl(F("{..}"),  F("&divide;"), divide, s, useURLencode);
  }
#endif // ifndef BUILD_NO_SPECIAL_CHARACTERS_STRINGCONVERTER
}

/********************************************************************************************\
   replace other system variables like %sysname%, %systime%, %ip%
 \*********************************************************************************************/
void parseControllerVariables(String& s, struct EventStruct *event, bool useURLencode) {
  parseEventVariables(s, event, useURLencode);
  s = parseTemplate(s, useURLencode);
}

// FIXME TD-er: These macros really increase build size.
// Simple macro to create the replacement string only when needed.
#define SMART_REPL(T, S) \
        if (s.indexOf(T) != -1) { repl((T), (S), s, useURLencode); }

void parseSingleControllerVariable(String           & s,
                                   struct EventStruct*event,
                                   uint8_t            taskValueIndex,
                                   bool               useURLencode) {
  SMART_REPL(F("%valname%"), getTaskValueName(event->TaskIndex, taskValueIndex));
}

#if FEATURE_MQTT_DISCOVER

void parseDeviceClassVariable(String                  & s,
                              const __FlashStringHelper*devclass,
                              bool                      useURLencode) { SMART_REPL(F("%devclass%"), devclass); }

void parseUniqueIdVariable(String      & s,
                           const String& uniqueId,
                           bool          useURLencode) { SMART_REPL(F("%unique_id%"), uniqueId); }

void parseElementIdVariable(String      & s,
                            const String& elementId,
                            bool          useURLencode) { SMART_REPL(F("%element_id%"), elementId); }

#endif // if FEATURE_MQTT_DISCOVER

#if FEATURE_STRING_VARIABLES

void parseValNameVariable(String      & s,
                          const String& valname,
                          bool          useURLencode) { SMART_REPL(F("%valname%"), valname); }

#endif // if FEATURE_STRING_VARIABLES

void parseSystemVariables(String& s, bool useURLencode)
{
  String MaskEscapedPercent;
  bool   mustReplaceEscapedPercent = hasEscapedCharacter(s, '%');

  if (mustReplaceEscapedPercent) {
    MaskEscapedPercent = static_cast<char>(0x04); // ASCII 0x04 = End of transmit
    s.replace(F("\\%"), MaskEscapedPercent);
  }

  parseSpecialCharacters(s, useURLencode);

  SystemVariables::parseSystemVariables(s, useURLencode);

  if (mustReplaceEscapedPercent) {
    s.replace(MaskEscapedPercent, F("\\%"));
  }
}

void parseEventVariables(String& s, struct EventStruct *event, bool useURLencode)
{
  if (s.indexOf('%') == -1) {
    return;
  }
  repl(F("%id%"), String(event->idx), s, useURLencode);

  const bool val_found   = s.indexOf(F("%val")) != -1;
  const bool vname_found = s.indexOf(F("%vname")) != -1;

  #if FEATURE_STRING_VARIABLES
  std::map<uint8_t, String> strVarNames;
  std::map<uint8_t, String> strVarValues;

  if (Settings.SendDerivedTaskValues(event->TaskIndex, event->ControllerIndex)) {
    String taskName = getTaskDeviceName(event->TaskIndex);
    taskName.toLowerCase();
    String postfix;
    const String search = getDerivedValueSearchAndPostfix(taskName, postfix);

    auto it       = customStringVar.begin();
    uint8_t varNr = VARS_PER_TASK; // %val5% and %vname5% and incrementing the number

    while (it != customStringVar.end()) {
      if (it->first.startsWith(search) && it->first.endsWith(postfix)) {
        String valueName    = it->first.substring(search.length(), it->first.indexOf('-'));
        const String vname2 = getDerivedValueName(taskName, valueName);

        if (!vname2.isEmpty()) {
          valueName = vname2;
        }

        if (!it->second.isEmpty()) {
          String value(it->second);
          value = parseTemplateAndCalculate(value);
          strVarNames.insert(std::pair<uint8_t, String>(varNr, valueName));
          strVarValues.insert(std::pair<uint8_t, String>(varNr, value));
          ++varNr; // increment after to keep the values & code below consistent
        }
      }
      else if (it->first.substring(0, search.length()).compareTo(search) > 0) {
        break;
      }
      ++it;
    }

  }
  #endif // if FEATURE_STRING_VARIABLES

  if (validTaskIndex(event->TaskIndex)) {
    if (val_found) {
      const uint8_t valueCount = (event->getSensorType() == Sensor_VType::SENSOR_TYPE_ULONG) ? 1 : getValueCountForTask(event->TaskIndex);

      for (uint8_t i = 0; i < valueCount; ++i) {
        String valstr = F("%val");
        valstr += (i + 1);
        valstr += '%';
        SMART_REPL(valstr, formatUserVarNoCheck(event, i));
      }

      #if FEATURE_STRING_VARIABLES
      auto it = strVarValues.begin();

      while (it != strVarValues.end()) {
        String valstr = F("%val");
        valstr += (it->first + 1);
        valstr += '%';
        SMART_REPL(valstr, it->second);
        ++it;
      }
      #endif // if FEATURE_STRING_VARIABLES
    }
  }

  SMART_REPL(F("%tskname%"), getTaskDeviceName(event->TaskIndex));

  if (vname_found) {
    const uint8_t valueCount = getValueCountForTask(event->TaskIndex);

    for (uint8_t i = 0; i < valueCount; ++i) {
      String vname = F("%vname");
      vname += (i + 1);
      vname += '%';

      SMART_REPL(vname, Cache.getTaskDeviceValueName(event->TaskIndex, i));
    }
    #if FEATURE_STRING_VARIABLES
    auto it = strVarNames.begin();

    while (it != strVarNames.end()) {
      String vname = F("%vname");
      vname += (it->first + 1);
      vname += '%';

      SMART_REPL(vname, it->second);
      ++it;
    }
    #endif // if FEATURE_STRING_VARIABLES
  }
}

#undef SMART_REPL

static bool getConvertArgumentString(const String& marker,
                                     const String& s,
                                     String      & argumentString,
                                     int         & startIndex,
                                     int         & endIndex) {


  startIndex = s.indexOf(marker);

  if (startIndex == -1) { return false; }

  int startIndexArgument = startIndex + marker.length();

  if (s.charAt(startIndexArgument) != '(') {
    return false;
  }
  ++startIndexArgument;
  endIndex = s.indexOf(')', startIndexArgument);

  if (endIndex == -1) { return false; }

  argumentString = s.substring(startIndexArgument, endIndex);

  if (argumentString.isEmpty()) { return false; }
  ++endIndex; // Must also strip ')' from the original string.
  return true;
}

static bool getConvertArgumentString(const __FlashStringHelper *marker,
                                     const String             & s,
                                     String                   & argumentString,
                                     int                      & startIndex,
                                     int                      & endIndex) {
  return getConvertArgumentString(String(marker), s, argumentString, startIndex, endIndex);
}

// Get the argument also as integer, as a float can't represent all integer values above 2^24, like a timestamp
static bool getFloatAndIntArgument(const String& argumentString, float& argument, int64_t& intArgument) {
  if (!validFloatFromString(argumentString, argument)) { return false; }

  if (!validInt64FromString(argumentString, intArgument)) {
    intArgument = static_cast<int64_t>(argument);
  }
  return true;
}

static bool getConvertArgument(const __FlashStringHelper *marker, const String& s, float& argument, int64_t& intArgument,
                               int& startIndex, int& endIndex) {
  String argumentString;

  if (getConvertArgumentString(marker, s, argumentString, startIndex, endIndex)) {
    return getFloatAndIntArgument(argumentString, argument, intArgument);
  }
  return false;
}

static bool getConvertArgument2(const __FlashStringHelper *marker, const String& s, float& arg1, int64_t& intArg1, float& arg2,
                                int& startIndex, int& endIndex) {
  String argumentString;

  if (getConvertArgumentString(marker, s, argumentString, startIndex, endIndex)) {
    const int pos_comma = argumentString.indexOf(',');

    if (pos_comma == -1) {
      return getFloatAndIntArgument(argumentString, arg1, intArg1); // Accept single argument, with second argument 0
    }

    if (getFloatAndIntArgument(argumentString.substring(0, pos_comma), arg1, intArg1)) {
      return validFloatFromString(argumentString.substring(pos_comma + 1), arg2);
    }
  }
  return false;
}

#if FEATURE_STRING_VARIABLES

static bool getConvertArgumentStr(const __FlashStringHelper *marker, const String& s, String& argument, int& startIndex, int& endIndex) {
  return getConvertArgumentString(marker, s, argument, startIndex, endIndex);
}


# define _MAX_STRFORMAT_ARGUMENTS 2 // Max. 2 numeric arguments for now to avoid strformat() from crashing when reading the 3rd argument
                                    // that's not there

// strformat() is called with 2 floating point values, so check the format only uses those.
// Any other format specifier would interpret the floating point value as something else, for example as a pointer to a string.
static bool isValidFloatFormat(const String& format) {
  const size_t length = format.length();
  int argCount{};

  for (size_t pos = 0; pos < length; ++pos) {
    if (format[pos] != '%') { continue; }
    ++pos;

    while (pos < length && (isDigit(format[pos]) || (format[pos] == '.') || (format[pos] == '-'))) { ++pos; }

    if (pos >= length) { break; }

    switch (format[pos])
    {
      case 'f':
        ++argCount;
        break;
      case 'c':
      case 's':
      case 'i':
      case 'd':
      case 'u':
      case 'b':
      case 'x':
      case 'X':
        return false;
      default: // Not using an argument
        break;
    }
  }
  return argCount <= _MAX_STRFORMAT_ARGUMENTS;
}

static bool getConvertArgumentStrFormat(const __FlashStringHelper *marker,
                                        const String             & s,
                                        String                   & argStr,
                                        float                    & arg1,
                                        float                    & arg2,
                                        int                      & startIndex,
                                        int                      & endIndex) {
  String argumentString;

  if (getConvertArgumentString(marker, s, argumentString, startIndex, endIndex)) {
    const int pos_comma = argumentString.indexOf(',');

    if (pos_comma == -1) { return false; } // At least 2 arguments required

    argStr = getCustomStringVar(argumentString.substring(0, pos_comma)); // Get String variable content

    if (argStr.isEmpty()) { // Not found or invalid variable name: probably provided a formatstring (not quoted, no commas!)
      argStr = argumentString.substring(0, pos_comma);
    }

    int pos_dollar = argStr.indexOf('$');
    int dollarCount{};

    while (pos_dollar != -1) {
      ++dollarCount;
      ++pos_dollar;
      pos_dollar = argStr.indexOf('$', pos_dollar);
    }

    // We support, 0, 1 or 2, $ formatting characters to avoid crashes and confusion with shorthand variables
    if (dollarCount > _MAX_STRFORMAT_ARGUMENTS) { return false; }

    argStr.replace('$', '%'); // Change to regular strformat() format specifiers

    if (!isValidFloatFormat(argStr)) { return false; }

    const int pos_comma2 = argumentString.indexOf(',', pos_comma + 1);

    if (pos_comma2 == -1) {
      return validFloatFromString(argumentString.substring(pos_comma + 1), arg1);
    }

    return validFloatFromString(argumentString.substring(pos_comma + 1, pos_comma2), arg1)
           && validFloatFromString(argumentString.substring(pos_comma2 + 1), arg2);
  }
  return false;
}

# undef _MAX_STRFORMAT_ARGUMENTS
#endif // if FEATURE_STRING_VARIABLES


// FIXME TD-er: These macros really increase build size
struct ConvertArgumentData {
  ConvertArgumentData(String& s, bool useURLencode)
    : str(s), intArg1(0), arg1(0.0f), arg2(0.0f), startIndex(0), endIndex(0),
    URLencode(useURLencode) {}

  ConvertArgumentData() = delete;

  String& str;
  String  str1;
  int64_t intArg1; // arg1 as integer
  float   arg1, arg2;
  int     startIndex;
  int     endIndex;
  bool    URLencode;

};

bool repl(ConvertArgumentData& data, const String& repl_str) {
  return repl(data.str.substring(data.startIndex, data.endIndex), repl_str, data.str, data.URLencode);
}

static bool getConvertArgument(const __FlashStringHelper *marker, ConvertArgumentData& data) {
  return getConvertArgument(marker, data.str, data.arg1, data.intArg1, data.startIndex, data.endIndex);
}

static bool getConvertArgument2(const __FlashStringHelper *marker, ConvertArgumentData& data) {
  return getConvertArgument2(marker, data.str, data.arg1, data.intArg1, data.arg2, data.startIndex, data.endIndex);
}

#if FEATURE_STRING_VARIABLES

static bool getConvertArgumentStr(const __FlashStringHelper *marker, ConvertArgumentData& data) {
  return getConvertArgumentStr(marker, data.str, data.str1, data.startIndex, data.endIndex);
}

static bool getConvertArgumentStrFormat(const __FlashStringHelper *marker, ConvertArgumentData& data) {
  return getConvertArgumentStrFormat(marker, data.str, data.str1, data.arg1, data.arg2, data.startIndex, data.endIndex);
}

#endif // if FEATURE_STRING_VARIABLES

#if FEATURE_STRING_VARIABLES

static String get_date_time_from_timestamp(time_t unix_timestamp, bool am_pm, bool iso_format) {
  struct tm ts;

  ts = *localtime(&unix_timestamp);

  return formatDateTimeString(ts, '-', ':', iso_format ? 'T' : ' ', am_pm && !iso_format)
         + (iso_format && am_pm ? node_time.getTimeZoneOffsetString() : F("Z"));
}

static String get_weekday_from_timestamp(time_t unix_timestamp) {
  struct tm ts;

  ts = *localtime(&unix_timestamp);

  return String(ts.tm_wday);
}

#endif // if FEATURE_STRING_VARIABLES

// Parse conversions marked with "%conv_marker%(float)"
// Must be called last, since all sensor values must be converted, processed, etc.
void parseStandardConversions(String& s, bool useURLencode) {
  if (s.indexOf(F("%c_")) == -1) {
    return; // Nothing to replace
  }

  ConvertArgumentData data(s, useURLencode);

  // These replacements should be done in a while loop per marker,
  // since they also replace the numerical parameter.
  // The marker may occur more than once per string, but with different parameters.
  #define SMART_CONV(T, FUN) \
          while (getConvertArgument((T), data)) { repl(data, (FUN)); }
  SMART_CONV(F("%c_w_dir%"),     getBearing(data.arg1))
  SMART_CONV(F("%c_c2f%"),       toString(CelsiusToFahrenheit(data.arg1), 2))
  SMART_CONV(F("%c_ms2Bft%"),    String(m_secToBeaufort(data.arg1)))
  SMART_CONV(F("%c_cm2imp%"),    centimeterToImperialLength(data.arg1))
  SMART_CONV(F("%c_mm2imp%"),    millimeterToImperialLength(data.arg1))
  SMART_CONV(F("%c_m2day%"),     toString(minutesToDay(data.arg1), 2))
  SMART_CONV(F("%c_m2dh%"),      minutesToDayHour(data.arg1))
  SMART_CONV(F("%c_m2dhm%"),     minutesToDayHourMinute(data.arg1))
  SMART_CONV(F("%c_m2hcm%"),     minutesToHourColonMinute(data.arg1))
  SMART_CONV(F("%c_s2dhms%"),    secondsToDayHourMinuteSecond(static_cast<int>(data.intArg1)))
  #if FEATURE_ESPEASY_P2P
  SMART_CONV(F("%c_uname%"),     getNameForUnit(data.arg1))
  SMART_CONV(F("%c_uage%"),      String(static_cast<int32_t>(getAgeForUnit(data.arg1) / 1000)))
  SMART_CONV(F("%c_ubuild%"),    String(getBuildnrForUnit(data.arg1)))
  SMART_CONV(F("%c_ubuildstr%"), formatSystemBuildNr(getBuildnrForUnit(data.arg1)))
  SMART_CONV(F("%c_uload%"),     toString(getLoadForUnit(data.arg1)))
  SMART_CONV(F("%c_utype%"),     String(getTypeForUnit(data.arg1)))
  SMART_CONV(F("%c_utypestr%"),  getTypeStringForUnit(data.arg1))
  #endif // if FEATURE_ESPEASY_P2P
  #if FEATURE_STRING_VARIABLES
  SMART_CONV(F("%c_ts2wday%"),   get_weekday_from_timestamp(static_cast<uint32_t>(data.intArg1)))
  #endif // if FEATURE_STRING_VARIABLES
  #ifndef LIMIT_BUILD_SIZE
  SMART_CONV(F("%c_d2r%"),       doubleToString(radians(data.arg1)))
  SMART_CONV(F("%c_r2d%"),       doubleToString(degrees(data.arg1)))
  #endif // ifndef LIMIT_BUILD_SIZE
  #undef SMART_CONV

  // Conversions with 2 parameters
  #define SMART_CONV(T, FUN) \
          while (getConvertArgument2((T), data)) { repl(data, (FUN)); }
  SMART_CONV(F("%c_dew_th%"),       toString(compute_dew_point_temp(data.arg1, data.arg2), 2))
  SMART_CONV(F("%c_2hex%"),         formatToHex_no_prefix(static_cast<uint32_t>(data.intArg1), data.arg2))
  #if FEATURE_ESPEASY_P2P
  SMART_CONV(F("%c_u2ip%"),         formatUnitToIPAddress(data.arg1, data.arg2))
  #endif
  SMART_CONV(F("%c_alt_pres_sea%"), toString(altitudeFromPressure(data.arg1, data.arg2), 2))
  SMART_CONV(F("%c_sea_pres_alt%"), toString(pressureElevation(data.arg1, data.arg2), 2))
  #if FEATURE_STRING_VARIABLES
  SMART_CONV(F("%c_ts2date%"),      get_date_time_from_timestamp(static_cast<uint32_t>(data.intArg1), !essentiallyZero(data.arg2), false))
  SMART_CONV(F("%c_ts2isodate%"),   get_date_time_from_timestamp(static_cast<uint32_t>(data.intArg1), !essentiallyZero(data.arg2), true))
  #endif // if FEATURE_STRING_VARIABLES

  #if FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
  SMART_CONV(F("%c_random%"), doubleToString(HwRandom_f(data.arg1, data.arg2), 3, true))
  #else
  SMART_CONV(F("%c_random%"), floatToString(HwRandom_f(data.arg1, data.arg2), 3, true))
  #endif // if FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
  SMART_CONV(F("%c_to2c%"),   toString(toTwosComplement(static_cast<int32_t>(data.intArg1), static_cast<uint8_t>(data.arg2)), 0))
  SMART_CONV(F("%c_fr2c%"),   toString(fromTwosComplement(static_cast<uint32_t>(data.intArg1), static_cast<uint8_t>(data.arg2)), 0))
  #undef SMART_CONV

  #if FEATURE_STRING_VARIABLES
  ESPEASY_RULES_FLOAT_TYPE tmp{};
  # define SMART_CONV(T, FUN) \
          while (getConvertArgumentStr((T), data)) { repl(data, (FUN)); }
  SMART_CONV(F("%c_isnum%"), String(validDoubleFromString(getCustomStringVar(data.str1), tmp) ? 1 : 0))
  # undef SMART_CONV

  // 1 string and 1 or 2 numeric arguments
  # define SMART_CONV(T, FUN) \
          while (getConvertArgumentStrFormat((T), data)) { repl(data, (FUN)); }
  SMART_CONV(F("%c_strf%"), strformat(data.str1, data.arg1, data.arg2))
  # undef SMART_CONV
  #endif // if FEATURE_STRING_VARIABLES
}

/********************************************************************************************\
   Find positional parameter in a char string
 \*********************************************************************************************/
bool HasArgv(const char *string, unsigned int argc) {
  String argvString;

  return GetArgv(string, argvString, argc);
}

bool GetArgv(const char *string, String& argvString, unsigned int argc, char separator) {
  const size_t string_len = strlen(string);
  unsigned int string_pos = 0, argc_pos = 0;

  return GetArgv(
    string,
    string_len,
    argvString,
    argc,
    string_pos,
    argc_pos,
    separator);
}

bool GetArgv(const char   *string,
             const size_t& string_len,
             String      & argvString,
             unsigned int  argc,
             unsigned int& string_pos,
             unsigned int& argc_pos,
             char          separator)
{
  // FIXME TD-er: Setting to 0 again, must fix not starting from beginning each time
  //  string_pos = 0; argc_pos = 0;
  int  pos_begin, pos_end;
  bool hasArgument = GetArgvBeginEnd(
    string,
    string_len,
    argc,
    pos_begin,
    pos_end,
    string_pos,
    argc_pos,
    separator);

  free_string(argvString);

  if (!hasArgument) { return false; }

  if ((pos_begin >= 0) && (pos_end >= 0) && (pos_end > pos_begin)) {
    argvString.reserve(pos_end - pos_begin);
    argvString.concat(string + pos_begin, pos_end - pos_begin);
    argvString.trim();
    argvString = stripQuotes(argvString);
  }
  return true;
}

bool ContainsAny(const String& str, const __FlashStringHelper *charsToFind)
{
  if (str.isEmpty()) { return false; }
  return ContainsAny(str, String(charsToFind));
}

bool ContainsAny(const String& str, const String& charsToFind)
{
  if (str.isEmpty()) { return false; }
  const size_t nrCharsToFind = charsToFind.length();

  for (size_t i = 0; i < nrCharsToFind; ++i) {
    if (str.indexOf(charsToFind[i]) != -1) { return true; }
  }
  return false;
}
