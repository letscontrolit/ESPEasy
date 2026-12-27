#include "../Helpers/JSON_helper.h"

/** Changelog:
 * 2026-12-27 tonhuisman: Limit number of decimals for larger values, to avoid showing rounding errors
 * 2026-08-04 tonhuisman: Parse JsonObject as name,value pairs,
 *                        Add recursive processing to retrieve the value
 *                        Add asJson parameter to get JSON-compliant values (quoted strings, bool as true/false,
 *                        arrays with [] and objects with {})
 * 2026-08-01 tonhuisman: Extracted JSON value parser from HTTPResponseParser by @chromoxdor
 *                        Support bool type by returning 1/0 for true/false
 */

#if FEATURE_JSON_PARSE
# include "../Helpers/ESPEasy_math.h"
# include "../Helpers/StringConverter.h"

static String getValueFromJson(JsonVariant value, bool asJson) {
  String result;

  if (value.is<int>()) {
    result += String(value.as<int>());
  } else if (value.is<float>()) {
    const double dValue = value.as<double>(); // Also on ESP8266, as a float is not accurate enough for 6 decimals
    # if FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
    const int nr_decimals = maxNrDecimals_fpType(dValue); // Larger values have less accurate decimals
    # else // if FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
    const int nr_decimals = ESPEASY_FLOAT_NR_DECIMALS;
    # endif // if FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE

    if (isnan(dValue) || isinf(dValue)) {
      result += F("null"); // NaN and Inf are not valid in JSON
    } else {
      result += doubleToString(dValue, nr_decimals, true);
    }
  } else if (value.is<const char *>()) {
    const String str(value.as<const char *>());
    result += asJson ? to_json_value(str, true) : str;
  } else if (value.is<bool>()) {
    if (asJson) {
      result += value.as<bool>() ? F("true") : F("false");
    } else {
      result += String(value.as<bool>() ? 1 : 0);
    }
  } else if (value.is<JsonArray>()) {
    // If the value is an array, iterate over its elements
    JsonArray array        = value.as<JsonArray>();
    size_t    currentIndex = 0; // To keep track of adding a comma

    if (asJson) {
      result += '[';
    }

    for (JsonVariant element : array) {
      if (currentIndex > 0) {
        result += ',';
      }
      result += getValueFromJson(element, asJson);
      ++currentIndex;
    }

    if (asJson) {
      result += ']';
    }
  } else if (value.is<JsonObject>()) {
    // if the value is a JSON Object, iterate over the attributes and return <name>,<value> pair(s), recursive
    auto   it           = value.as<JsonObject>().begin();
    size_t    currentIndex = 0; // To keep track of adding a comma

    if (asJson) {
      result += '{';
    }
    while (it != value.as<JsonObject>().end()) {
      if (currentIndex > 0) {
        result += ',';
      }

      const String key(it->key().c_str());
      result += asJson ? to_json_value(key, true) : key;
      result += asJson ? ':' : ',';
      result += getValueFromJson(it->value(), asJson);

      ++currentIndex;
      ++it;
    }
    if (asJson) {
      result += '}';
    }
  } else {
    result += F("null");
  }

  return result;
}

String getValueFromJson(DynamicJsonDocument *root,
                        String               key,
                        bool                 asJson) {
  // Process the key and navigate the JSON
  JsonVariant value = *root;
  size_t start      = 0;
  size_t end;
  String result;

  while ((end = key.indexOf('.', start)) != -1) {
    const String part = key.substring(start, end);
    start = end + 1;

    // Look for an array e.g., "result[0]" → object "result", index 0
    const int bracketStart = part.indexOf('[');

    if (bracketStart != -1) {
      const String objectName = part.substring(0, bracketStart);
      const String indexStr   = part.substring(bracketStart + 1, part.indexOf(']', bracketStart));

      if (objectName.length() > 0) {
        value = value[objectName]; // Access the object
      }

      if (value.is<JsonArray>()) {
        value = value[indexStr.toInt()];
      } else {
        value = value[indexStr]; // fallback if not actually array
      }
    } else {
      // Normal object access without array
      value = value[part];
    }

    if (value.isNull()) {
      break; // Key path is invalid
    }
  }

  if (!value.isNull()) {
    const String lastPart     = key.substring(start);
    const int    bracketStart = lastPart.indexOf('[');

    if (bracketStart != -1) {
      const String objectName = lastPart.substring(0, bracketStart);
      const String indexStr   = lastPart.substring(bracketStart + 1, lastPart.indexOf(']', bracketStart));

      if (objectName.length() > 0) {
        value = value[objectName];
      }

      if (value.is<JsonArray>()) {
        value = value[indexStr.toInt()];
      } else {
        value = value[indexStr];
      }
    } else {
      value = value[lastPart];
    }
  }

  // Append the value to the CSV string if it exists
  if (value.isNull()) {
    result += F("null");
  } else {
    result += getValueFromJson(value, asJson);
  }

  return result;
}

#endif // if FEATURE_JSON_PARSE
