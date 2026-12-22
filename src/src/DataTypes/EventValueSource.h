#ifndef DATATYPES_EVENT_VALUE_SOURCE_H
#define DATATYPES_EVENT_VALUE_SOURCE_H

#include "../../ESPEasy_common.h"

struct EventValueSourceGroup {
  enum class Enum : uint8_t {
    CREDENTIALS,
    RESTRICTED,
    RESTRICTED_LOCAL_ONLY,  // Accept only from local or serial
    ALL

  };

};


struct EventValueSource {
  // Keep the values as they can be used by other/older builds to communicate with ESPEasy
  enum class Enum : uint8_t {
    VALUE_SOURCE_NOT_SET          = 0,
    VALUE_SOURCE_SYSTEM           = 1,
    VALUE_SOURCE_SERIAL           = 2,
    VALUE_SOURCE_HTTP             = 3,
    VALUE_SOURCE_MQTT             = 4,
    VALUE_SOURCE_UDP              = 5,
    VALUE_SOURCE_WEB_FRONTEND     = 6,
    VALUE_SOURCE_RULES            = 7,
    VALUE_SOURCE_RULES_RESTRICTED = 8,

    VALUE_SOURCE_NR_VALUES

  };

  static bool                       allowedRestricted(EventValueSource::Enum eventSource);
  static bool                       allowedRestricted(struct EventStruct *event);


  static bool                       SourceNeedsStatusUpdate(EventValueSource::Enum eventSource);

  static bool                       isExternalSource(EventValueSource::Enum eventSource);

  static const __FlashStringHelper* toString(Enum);

  static bool                       partOfGroup(EventValueSource::Enum      source,
                                                EventValueSourceGroup::Enum group);

};


#endif // DATATYPES_EVENT_VALUE_SOURCE_H
