#include "../DataTypes/EventValueSource.h"

#include "../DataStructs/ESPEasy_EventStruct.h"
#include "../Globals/SecuritySettings.h"
#include "../WebServer/AccessControl.h"

bool EventValueSource::allowedRestricted(EventValueSource::Enum eventSource)
{
  switch (eventSource)
  {
    case EventValueSource::Enum::VALUE_SOURCE_NOT_SET:
    case EventValueSource::Enum::VALUE_SOURCE_NR_VALUES:
      return false;

    case EventValueSource::Enum::VALUE_SOURCE_SERIAL:
    case EventValueSource::Enum::VALUE_SOURCE_RULES:
    case EventValueSource::Enum::VALUE_SOURCE_SYSTEM:
      return true;
    case EventValueSource::Enum::VALUE_SOURCE_MQTT:
    case EventValueSource::Enum::VALUE_SOURCE_UDP:
      return false;
    case EventValueSource::Enum::VALUE_SOURCE_RULES_RESTRICTED:
      // FIXME TD-er: This is incorrect, as this means you can't run restricted calls if a password has been set.
      return !SecuritySettings.hasAdminPassword();
    case EventValueSource::Enum::VALUE_SOURCE_HTTP:
    case EventValueSource::Enum::VALUE_SOURCE_WEB_FRONTEND:
      return isLoggedIn(false);
  }
  return false;
}


bool EventValueSource::allowedRestricted(struct EventStruct *event)
{
  return EventValueSource::allowedRestricted(event->Source);
}


const __FlashStringHelper * EventValueSource::toString(Enum source)
{
  switch (source)
  {
    case EventValueSource::Enum::VALUE_SOURCE_SYSTEM:           return F("System");
    case EventValueSource::Enum::VALUE_SOURCE_SERIAL:           return F("Serial");
    case EventValueSource::Enum::VALUE_SOURCE_UDP:              return F("UDP");
    case EventValueSource::Enum::VALUE_SOURCE_WEB_FRONTEND:     return F("Web");
    case EventValueSource::Enum::VALUE_SOURCE_RULES:            return F("Rules");
    case EventValueSource::Enum::VALUE_SOURCE_HTTP:             return F("HTTP");
    case EventValueSource::Enum::VALUE_SOURCE_MQTT:             return F("MQTT");
    case EventValueSource::Enum::VALUE_SOURCE_RULES_RESTRICTED: return F("Restricted Rules");

    case EventValueSource::Enum::VALUE_SOURCE_NOT_SET:
    case EventValueSource::Enum::VALUE_SOURCE_NR_VALUES:
      break;
  }
  return F("");
}

bool EventValueSource::partOfGroup(EventValueSource::Enum source, EventValueSourceGroup::Enum group)
{
  switch (source)
  {
    case EventValueSource::Enum::VALUE_SOURCE_NOT_SET:
    case EventValueSource::Enum::VALUE_SOURCE_NR_VALUES:
      return false;
    case EventValueSource::Enum::VALUE_SOURCE_SYSTEM:
    case EventValueSource::Enum::VALUE_SOURCE_SERIAL:
    case EventValueSource::Enum::VALUE_SOURCE_UDP:
    case EventValueSource::Enum::VALUE_SOURCE_RULES:
      return true;
    case EventValueSource::Enum::VALUE_SOURCE_WEB_FRONTEND:
    case EventValueSource::Enum::VALUE_SOURCE_HTTP:
    case EventValueSource::Enum::VALUE_SOURCE_MQTT:
    case EventValueSource::Enum::VALUE_SOURCE_RULES_RESTRICTED:
      return group == EventValueSourceGroup::Enum::ALL || EventValueSource::allowedRestricted(source);
  }
  return false;
}

bool EventValueSource::SourceNeedsStatusUpdate(EventValueSource::Enum eventSource)
{
  switch (eventSource)
  {
    case EventValueSource::Enum::VALUE_SOURCE_HTTP:
    case EventValueSource::Enum::VALUE_SOURCE_SERIAL:
    case EventValueSource::Enum::VALUE_SOURCE_MQTT:
    case EventValueSource::Enum::VALUE_SOURCE_WEB_FRONTEND:
      return true;

    default:
      break;
  }
  return false;
}

bool EventValueSource::isExternalSource(EventValueSource::Enum eventSource)
{
  switch (eventSource)
  {
    case EventValueSource::Enum::VALUE_SOURCE_NOT_SET:
    // FIXME TD-er: What to do with VALUE_SOURCE_NOT_SET ?
    case EventValueSource::Enum::VALUE_SOURCE_SYSTEM:
    case EventValueSource::Enum::VALUE_SOURCE_RULES:
    case EventValueSource::Enum::VALUE_SOURCE_RULES_RESTRICTED:
      break;

    case EventValueSource::Enum::VALUE_SOURCE_SERIAL:
    case EventValueSource::Enum::VALUE_SOURCE_UDP:
    case EventValueSource::Enum::VALUE_SOURCE_WEB_FRONTEND:
    case EventValueSource::Enum::VALUE_SOURCE_HTTP:
    case EventValueSource::Enum::VALUE_SOURCE_MQTT:
    case EventValueSource::Enum::VALUE_SOURCE_NR_VALUES:
      return true;
  }
  return false;
}