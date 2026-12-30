#include "../Commands/UPD.h"

#include "../../ESPEasy/net/ESPEasyNetwork.h"
#include "../ESPEasyCore/ESPEasy_Log.h"
#include "../Globals/Settings.h"
#include "../Helpers/Misc.h"
#include "../Helpers/Networking.h"
#include "../Helpers/StringConverter.h"
#include "../Helpers/StringParser.h"

String Command_UDP_Port(command_case_data& data)
{
  return Command_GetORSetUInt32_t(data, F("UDPPort:"),
                                  &Settings.UDPPort,
                                  1);
}

#if FEATURE_ESPEASY_P2P

const __FlashStringHelper* Command_UDP_Test(struct EventStruct *event, const char *Line)
{
  for (int x = 0; x < event->Par2; x++)
  {
    String eventName = "Test ";
    eventName += x;
    SendUDPCommand(event->Par1, eventName.c_str(), eventName.length());
  }
  return return_command_success_flashstr();
}

const __FlashStringHelper* Command_UPD_SendTo(struct EventStruct *event, const char *Line)
{
  int destUnit = parseCommandArgumentInt(Line, 1);

  if ((destUnit > 0) && (destUnit < 255))
  {
    String eventName = tolerantParseStringKeepCase(Line, 3);
    stripEscapeCharacters(eventName);

    if (eventName.length() >= UDP_PACKETSIZE_MAX) {
      // The receiving node ignores packets of this size
      addLog(LOG_LEVEL_ERROR, F("SendTo: Command too long"));
      return return_command_failed_flashstr();
    }
    SendUDPCommand(destUnit, eventName.c_str(), eventName.length());
  }
  return return_command_success_flashstr();
}

#endif // FEATURE_ESPEASY_P2P

const __FlashStringHelper* Command_UDP_SendToUPD(struct EventStruct *event, const char *Line)
{
  return Command_UDP_SendToUPD(event, Line, false);
}

const __FlashStringHelper* Command_UDP_SendToUPDMix(struct EventStruct *event, const char *Line)
{
  return Command_UDP_SendToUPD(event, Line, true);
}

const __FlashStringHelper* Command_UDP_SendToUPD(struct EventStruct *event, const char *Line, const bool handleMix)
{
  if (ESPEasy::net::NetworkConnected()) {
    const String ip   = parseString(Line, 2);
    const int    port = parseCommandArgumentInt(Line, 2, -1);

    if ((port < 0) || (port > 65535)) {
      return return_command_failed_flashstr();
    }

    // FIXME TD-er: This command is not using the tolerance setting
    // tolerantParseStringKeepCase(Line, 4);
    String message;
    std::vector<uint8_t> argument;

    if (handleMix) {
      argument = parseHexTextData(Line, 4);
    } else {
      message = parseStringToEndKeepCase(Line, 4);
    }
    IPAddress UDP_IP;

    if (UDP_IP.fromString(ip)) {
      WiFiUDP udp;

      if (!beginWiFiUDP_randomPort(udp)) {
        return return_command_failed_flashstr();
      }

      FeedSW_watchdog();
      udp.beginPacket(UDP_IP, port);

      if (handleMix) {
        udp.write(&argument[0], argument.size());
      } else {
        #if defined(ESP8266)
        udp.write(message.c_str(),                                    message.length());
        #endif // if defined(ESP8266)
        #if defined(ESP32)
        udp.write(reinterpret_cast<const uint8_t *>(message.c_str()), message.length());
        #endif // if defined(ESP32)
      }
      udp.endPacket();
      FeedSW_watchdog();
      delay(0);
    }
    return return_command_success_flashstr();
  }
  return return_not_connected();
}
