#include "../Helpers/NWAccessControl.h"

#include "../ESPEasyNetwork.h"
#include "../Globals/NWPlugins.h"

#include "../../../src/Globals/SecuritySettings.h"
#include "../../../src/Globals/Settings.h"
#include "../../../src/Helpers/Networking.h"
#include "../../../src/Helpers/StringConverter.h"

#ifdef ESP8266
# include <ESP8266WiFi.h>
#endif

namespace ESPEasy {
namespace net {


// ********************************************************************************
// Allowed IP range check
// ********************************************************************************

bool ipInAllowedSubnet(const IPAddress& ip)
{
  String ip_str = ip.toString();

  for (networkIndex_t x = 0; x < NETWORK_MAX; x++) {
    EventStruct tempEvent;
    tempEvent.NetworkIndex = x;

    if (NWPluginCall(NWPlugin::Function::NWPLUGIN_CLIENT_IP_WEB_ACCESS_ALLOWED, &tempEvent, ip_str)) {
      return true;
    }
  }
  return false;
}

// Get whether the client is in the subnet of the network interface and
// whether it is connected to the IP address of that network interface.
// Return false when the network interface is not enabled or has no IP address.
static bool matchNetworkInterface(networkIndex_t   index,
                                  const IPAddress& clientIP,
                                  const IPAddress& localIP,
                                  bool           & clientInSubnet,
                                  bool           & connectedToInterface)
{
  clientInSubnet       = false;
  connectedToInterface = false;

  if (!Settings.getNetworkEnabled(index)) { return false; }

#ifdef ESP32
  EventStruct tempEvent;
  tempEvent.NetworkIndex = index;
  String dummy;

  if (!NWPluginCall(NWPlugin::Function::NWPLUGIN_GET_INTERFACE, &tempEvent, dummy) ||
      (tempEvent.networkInterface == nullptr)) { return false; }

  clientInSubnet = NWPlugin::IP_in_subnet(clientIP, tempEvent.networkInterface);

  const IPAddress interfaceIP = NWPlugin::get_IP_address(NWPlugin::get_IP_type(localIP), tempEvent.networkInterface);
#endif // ifdef ESP32
#ifdef ESP8266
  IPAddress interfaceIP;
  IPAddress subnet(255, 255, 255, 0);

  if (index == NETWORK_INDEX_WIFI_STA) {
    interfaceIP = WiFi.localIP();
    subnet      = WiFi.subnetMask();
  } else if (index == NETWORK_INDEX_WIFI_AP) {
    interfaceIP = WiFi.softAPIP();
  }

  if (!IPAddressSet(interfaceIP)) { return false; }

  clientInSubnet = NWPlugin::IP_in_subnet(interfaceIP, clientIP, subnet);
#endif // ifdef ESP8266

  connectedToInterface = IPAddressSet(interfaceIP) && (interfaceIP == localIP);
  return clientInSubnet || connectedToInterface;
}

bool ipBlockedByNetworkInterface(const IPAddress& clientIP, const IPAddress& localIP)
{
  bool inBlockedSubnet = false;
  bool inOtherSubnet   = false;

  for (networkIndex_t x = 0; x < NETWORK_MAX; x++) {
    bool clientInSubnet, connectedToInterface;

    if (matchNetworkInterface(x, clientIP, localIP, clientInSubnet, connectedToInterface)) {
      if (Settings.getNetworkInterfaceSubnetBlockClientIP(x)) {
        if (connectedToInterface) { return true; }
        inBlockedSubnet |= clientInSubnet;
      } else {
        inOtherSubnet |= clientInSubnet;
      }
    }
  }

  // A client can reach the IP address of another network interface of this node,
  // so also check the subnet the client is in.
  // Two network interfaces may be connected to the same subnet, then the not blocked one can still be used.
  return inBlockedSubnet && !inOtherSubnet;
}

String describeAllowedIPrange() {
  return describeAllowedIPrange(ESPEasy::net::NetworkLocalIP());
}

String describeAllowedIPrange(const IPAddress& ip) {
  if (SecuritySettings.IPblockLevel == ALL_ALLOWED) {
    return F("All Allowed");
  }
  String allowedRange;
  String ip_str = ip.toString();

  for (networkIndex_t x = 0; x < NETWORK_MAX; x++) {
    EventStruct tempEvent;
    tempEvent.NetworkIndex = x;

    // Ignore the result, as the range must also be described when this IP is not allowed
    NWPluginCall(NWPlugin::Function::NWPLUGIN_CLIENT_IP_WEB_ACCESS_ALLOWED, &tempEvent, ip_str);

    if (!tempEvent.String1.isEmpty() && !tempEvent.String2.isEmpty()) {
      if (!allowedRange.isEmpty()) { allowedRange += F(", "); }
      allowedRange +=  tempEvent.String1;
      allowedRange +=  F(" - ");
      allowedRange +=  tempEvent.String2;
    }
  }
  return allowedRange;
}

} // namespace net
} // namespace ESPEasy
