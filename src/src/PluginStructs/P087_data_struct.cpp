#include "../PluginStructs/P087_data_struct.h"

#ifdef USES_P087


// Needed also here for PlatformIO's library finder as the .h file
// is in a directory which is excluded in the src_filter
# include <ESPeasySerial.h>
# include <Regexp.h>


# include <vector>


P087_data_struct::~P087_data_struct() {
  delete easySerial;
  easySerial = nullptr;
}

void P087_data_struct::reset() {
  delete easySerial;
  easySerial = nullptr;
}

bool P087_data_struct::init(ESPEasySerialPort port, const int16_t serial_rx, const int16_t serial_tx, uint32_t baudrate,
                            uint8_t config) {
  if ((serial_rx < 0) && (serial_tx < 0)) {
    return false;
  }
  reset();
  easySerial = new (std::nothrow) ESPeasySerial(port, serial_rx, serial_tx);

  if (isInitialized()) {
    # if defined(ESP8266)
    easySerial->begin(baudrate, (SerialConfig)config);
    # elif defined(ESP32)
    easySerial->begin(baudrate, config);
    # endif // if defined(ESP8266)
    return true;
  }
  return false;
}

void P087_data_struct::post_init() {
  for (uint8_t i = 0; i < P87_MAX_CAPTURE_INDEX; ++i) {
    capture_index_used[i] = false;
  }
  regex_empty = _lines[P087_REGEX_POS].isEmpty();
  # ifndef BUILD_NO_DEBUG
  String log = F("P087_post_init:");
  # endif // ifndef BUILD_NO_DEBUG

  for (uint8_t i = 0; i < P087_NR_FILTERS; ++i) {
    // Create some quick lookup table to see if we have a filter for the specific index
    capture_index_must_not_match[i] = _lines[i * 3 + P087_FIRST_FILTER_POS + 1].toInt() == P087_Filter_Comp::NotEqual;
    int index = _lines[i * 3 + P087_FIRST_FILTER_POS].toInt();

    // Index is negative when not used.
    if ((index >= 0) && (index < P87_MAX_CAPTURE_INDEX) && (_lines[i * 3 + P087_FIRST_FILTER_POS + 2].length() > 0)) {
      # ifndef BUILD_NO_DEBUG
      log += strformat(F(" %d:%d"), i, index);
      # endif // ifndef BUILD_NO_DEBUG
      capture_index[i]          = index;
      capture_index_used[index] = true;
    }
  }
  # ifndef BUILD_NO_DEBUG
  addLogMove(LOG_LEVEL_DEBUG, log);
  # endif // ifndef BUILD_NO_DEBUG
}

bool P087_data_struct::isInitialized() const {
  return easySerial != nullptr;
}

void P087_data_struct::sendString(const String& data) {
  if (isInitialized() && (!data.isEmpty())) {
    setDisableFilterWindowTimer();
    easySerial->write(data.c_str());

    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(LOG_LEVEL_INFO, concat(F("Proxy: Sending: "), data));
    }
  }
}

void P087_data_struct::sendData(uint8_t *data, size_t size) {
  if (isInitialized() && size) {
    setDisableFilterWindowTimer();
    easySerial->write(data, size);

    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(LOG_LEVEL_INFO, strformat(F("Proxy: Sending %d bytes."), size));
    }
  }
}

bool P087_data_struct::loop() {
  if (!isInitialized()) {
    return false;
  }
  bool fullSentenceReceived = false;

  if (easySerial != nullptr) {
    int available = easySerial->available();

    while (available > 0 && !fullSentenceReceived) {
      // Look for end marker
      uint8_t c = easySerial->read();
      --available;

      if (available == 0) {
        available = easySerial->available();
        delay(0);
      }
      # ifdef LIMIT_BUILD_SIZE
      const bool addCharacter = (10u != c);
      const bool finished     = (13u == c);
      # else // ifdef LIMIT_BUILD_SIZE
      bool addCharacter = (10u != c) || handle_binary;  // Skip LF in ascii-mode
      bool finished     = (13u == c) && !handle_binary; // Done on CR in ascii-mode

      if (0 != fixed_length) {
        // There is no end marker, so this character is part of the message, only skip CR and LF in ascii-mode
        if (handle_binary || ((10u != c) && (13u != c))) {
          sentence_part += static_cast<char>(c);
        }
        addCharacter = false; // Already added
        finished     = (sentence_part.length() >= fixed_length);

        if (finished) {
          available = 0; // Forced exit
        }
      }
      # endif // ifdef LIMIT_BUILD_SIZE
      const size_t length = sentence_part.length();

      if (finished) {
        bool valid = length > 0;

        for (size_t i = 0; i < length && valid
             # ifndef LIMIT_BUILD_SIZE
             && !handle_binary // Skip valid-ascii check
             # endif // ifndef LIMIT_BUILD_SIZE
             ; ++i) {
          if ((sentence_part[i] > 127) || (sentence_part[i] < 32)) {
            sentence_part = EMPTY_STRING;
            ++sentences_received_error;
            valid = false;
          }
        }

        if (valid) {
          fullSentenceReceived = true;
          last_sentence        = sentence_part;
          sentence_part        = EMPTY_STRING;
        }
      }
      else if (addCharacter) {
        sentence_part += static_cast<char>(c);
      }

      if (max_length_reached()) { fullSentenceReceived = true; }
    }
  }

  if (fullSentenceReceived) {
    ++sentences_received;
    length_last_received = last_sentence.length();
  }
  # ifndef LIMIT_BUILD_SIZE
  else if (handle_binary && last_sentence.isEmpty() && !sentence_part.isEmpty()) { // Receive binary data (no end-marker)
    fullSentenceReceived = true;
    last_sentence        = sentence_part;
    sentence_part        = EMPTY_STRING;
    ++sentences_received;
    length_last_received = last_sentence.length();
  }
  # endif // ifndef LIMIT_BUILD_SIZE

  return fullSentenceReceived;
}

bool P087_data_struct::getSentence(String& string) {
  string = last_sentence;

  if (string.isEmpty()) {
    return false;
  }
  last_sentence = EMPTY_STRING;
  return true;
}

void P087_data_struct::getSentencesReceived(uint32_t& succes, uint32_t& error, uint32_t& length_last) const {
  succes      = sentences_received;
  error       = sentences_received_error;
  length_last = length_last_received;
}

void P087_data_struct::setMaxLength(uint16_t maxlenght) {
  max_length = maxlenght;
}

void P087_data_struct::setLine(uint8_t varNr, const String& line) {
  if (varNr < P87_Nlines) {
    _lines[varNr] = line;
  }
}

String P087_data_struct::getRegEx() const {
  return _lines[P087_REGEX_POS];
}

uint16_t P087_data_struct::getRegExpMatchLength() const {
  return _lines[P087_NR_CHAR_USE_POS].toInt();
}

uint32_t P087_data_struct::getFilterOffWindowTime() const {
  return _lines[P087_FILTER_OFF_WINDOW_POS].toInt();
}

P087_Match_Type P087_data_struct::getMatchType() const {
  return static_cast<P087_Match_Type>(_lines[P087_MATCH_TYPE_POS].toInt());
}

bool P087_data_struct::invertMatch() const {
  switch (getMatchType()) {
    case Regular_Match:          // fallthrough
    case Global_Match:
      break;
    case Regular_Match_inverted: // fallthrough
    case Global_Match_inverted:
      return true;
    case Filter_Disabled:
      break;
  }
  return false;
}

bool P087_data_struct::globalMatch() const {
  switch (getMatchType()) {
    case Regular_Match: // fallthrough
    case Regular_Match_inverted:
      break;
    case Global_Match:  // fallthrough
    case Global_Match_inverted:
      return true;
    case Filter_Disabled:
      break;
  }
  return false;
}

String P087_data_struct::getFilter(uint8_t lineNr, uint8_t& capture, P087_Filter_Comp& comparator) const
{
  uint8_t varNr = lineNr * 3 + P087_FIRST_FILTER_POS;

  if ((varNr + 3) > P87_Nlines) { return EMPTY_STRING; }

  capture    = _lines[varNr++].toInt();
  comparator = equals(_lines[varNr++], '1') ? P087_Filter_Comp::NotEqual : P087_Filter_Comp::Equal;
  return _lines[varNr];
}

void P087_data_struct::setDisableFilterWindowTimer() {
  if (getFilterOffWindowTime() == 0) {
    disable_filter_window = 0;
  }
  else {
    disable_filter_window = millis() + getFilterOffWindowTime();
  }
}

bool P087_data_struct::disableFilterWindowActive() const {
  if (disable_filter_window != 0) {
    if (!timeOutReached(disable_filter_window)) {
      // We're still in the window where filtering is disabled
      return true;
    }
  }
  return false;
}

// The callback function has no argument to pass the object, so set this before calling GlobalMatch()
static std::vector<P087_capture_tuple> *P087_active_capture_vector = nullptr;


// called for each match
void P087_data_struct::match_callback(const char *match, const unsigned int length, const MatchState& ms)
{
  if (nullptr == P087_active_capture_vector) { return; }

  for (uint8_t i = 0; i < ms.level; i++)
  {
    P087_capture_tuple tuple;
    tuple.first  = i;
    tuple.second = ms.GetCapture(i);
    P087_active_capture_vector->push_back(tuple);
  } // end of for each capture
}

bool P087_data_struct::matchRegexp(String& received) const {
  size_t strlength = received.length();

  if (strlength == 0) {
    return false;
  }

  if (regex_empty || (getMatchType() == Filter_Disabled)) {
    return true;
  }


  const uint32_t regexp_match_length = getRegExpMatchLength();

  if ((regexp_match_length > 0) && (strlength > regexp_match_length)) {
    strlength = regexp_match_length;
  }

  // We need to do a const_cast here, but this only is valid as long as we
  // don't call a replace function from regexp.
  MatchState ms(const_cast<char *>(received.c_str()), strlength);

  bool match_result = false;

  capture_vector.clear();
  P087_active_capture_vector = &capture_vector;
  ms.GlobalMatch(getRegEx().c_str(), match_callback); // To allow the matched values be retrieved also when not using Global Match option
  P087_active_capture_vector = nullptr;

  if (globalMatch()) {
    const uint8_t vectorlength = capture_vector.size();

    for (uint8_t i = 0; i < vectorlength; ++i) {
      if ((capture_vector[i].first < P87_MAX_CAPTURE_INDEX) && capture_index_used[capture_vector[i].first]) {
        for (uint8_t n = 0; n < P087_NR_FILTERS; ++n) {
          unsigned int lines_index = n * 3 + P087_FIRST_FILTER_POS + 2;

          if ((capture_index[n] == capture_vector[i].first) && !(_lines[lines_index].isEmpty())) {
            String log;
            log.reserve(32);
            log = strformat(F("P087: Index: %d Found %s"), capture_vector[i].first, capture_vector[i].second.c_str());

            // Found a Capture Filter with this capture index.
            if (capture_vector[i].second.equals(_lines[lines_index])) {
              log += F(" Matches");

              // Found a match. Now check if it is supposed to be one or not.
              if (capture_index_must_not_match[n]) {
                log += F(" (!=)");
                addLogMove(LOG_LEVEL_INFO, log);
                return false;
              } else {
                match_result = true;
                log         += F(" (==)");
              }
            } else {
              log += F(" No Match");

              if (capture_index_must_not_match[n]) {
                log += F(" (!=)");
              } else {
                log += F(" (==)");
              }
              log += ' ';
              log += _lines[lines_index];
            }
            addLogMove(LOG_LEVEL_INFO, log);
          }
        }
      }
    }

    // capture_vector.clear(); // KEEP so we can use plugin_get_config_value to retrieve the values
  } else {
    char result = ms.Match(getRegEx().c_str());

    if (result == REGEXP_MATCHED) {
      # ifndef BUILD_NO_DEBUG

      if (loglevelActiveFor(LOG_LEVEL_DEBUG)) {
        addLogMove(LOG_LEVEL_DEBUG, strformat(F("Match at: %d Match Length: %d"), ms.MatchStart, ms.MatchLength));
      }
      # endif // ifndef BUILD_NO_DEBUG
      match_result = true;
    }
  }
  return match_result;
}

const __FlashStringHelper * P087_data_struct::MatchType_toString(P087_Match_Type matchType) {
  switch (matchType)
  {
    case P087_Match_Type::Regular_Match:          return F("Regular Match");
    case P087_Match_Type::Regular_Match_inverted: return F("Regular Match inverted");
    case P087_Match_Type::Global_Match:           return F("Global Match");
    case P087_Match_Type::Global_Match_inverted:  return F("Global Match inverted");
    case P087_Match_Type::Filter_Disabled:        return F("Filter Disabled");
  }
  return F("");
}

bool P087_data_struct::max_length_reached() const {
  if (max_length == 0) { return false; }
  return sentence_part.length() >= max_length;
}

void P087_data_struct::setLastSentence(String string) {
  last_sentence = string;
}

bool P087_data_struct::plugin_get_config_value(struct EventStruct *event,
                                               String            & string) {
  bool success               = false;
  const uint8_t vectorlength = capture_vector.size();
  char sep                   = '.';

  if ((-1 == string.indexOf(sep)) && (string.indexOf(',') >= 0)) {
    sep = ',';
  }
  const String cmd = parseString(string, 1, sep);

  # ifndef BUILD_NO_DEBUG
  addLog(LOG_LEVEL_DEBUG, concat(F("P087: Before GetConfig: "), string));
  # endif // ifndef BUILD_NO_DEBUG

  if (equals(cmd, F("group"))) {
    int32_t par2;

    if (validIntFromString(parseString(string, 2, sep), par2) &&
        (par2 >= 0)) {
      for (uint8_t i = 0; i < vectorlength && !success; ++i) { // Stop when we find the requested group
        # ifndef BUILD_NO_DEBUG
        addLog(LOG_LEVEL_DEBUG, strformat(F("P087: get group: %d = %s"),
                                          capture_vector[i].first,
                                          capture_vector[i].second.c_str()));
        # endif // ifndef BUILD_NO_DEBUG

        if (par2 == capture_vector[i].first) {
          string  = capture_vector[i].second;
          success = true;
        }
      }
    }
  }  else
  if (equals(cmd, F("next"))) {                                    // Get next group value after matching name
    const String name_ = parseString(string, 2, sep);

    for (uint8_t i = 0; i < (vectorlength - 1) && !success; ++i) { // Stop when we find the requested name
                                                                   // Loops until 1 BEFORE the end of the vector!
      # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_DEBUG, strformat(F("P087: get next: %d = %s => %s"),
                                        capture_vector[i].first,
                                        capture_vector[i].second.c_str(),
                                        capture_vector[i + 1].second.c_str()));
      # endif // ifndef BUILD_NO_DEBUG

      if (name_.equalsIgnoreCase(capture_vector[i].second)) {
        string  = capture_vector[i + 1].second; // Take NEXT value
        success = true;
      }
    }
  } // else...
  # ifndef BUILD_NO_DEBUG
  addLog(LOG_LEVEL_DEBUG, concat(F("P087: After GetConfig: "), string));
  # endif // ifndef BUILD_NO_DEBUG

  return success;
}

#endif // USES_P087
