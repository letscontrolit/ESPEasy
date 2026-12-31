#ifdef ESP8266

#include "../../ESPEasy/net/ESPEasyNetwork.h"

#include "../../src/ESPEasyCore/ESPEasy_Log.h"

#include "../../src/Globals/ESPEasy_time.h"
#include "../../src/Globals/Settings.h"

#include "../../src/Helpers/NetworkStatusLED.h"
#include "../../src/Helpers/Networking.h"
#include "../../src/Helpers/StringConverter.h"
#include "../../src/Helpers/MDNS_Helper.h"

#include "../net/Globals/ESPEasyWiFiEvent.h"
#include "../net/Globals/NetworkState.h"
#include "../net/wifi/ESPEasyWifi.h"


namespace ESPEasy {
namespace net {

void setNetworkMedium(NetworkMedium_t new_medium) {
  if (new_medium == NetworkMedium_t::Ethernet) {
    new_medium = NetworkMedium_t::WIFI;
  }

  if (new_medium == active_network_medium) {
    return;
  }

  switch (active_network_medium)
  {
    case NetworkMedium_t::Ethernet:
      break;
    case NetworkMedium_t::WIFI:
//      WiFiEventData.timerAPoff.setMillisFromNow(WIFI_AP_OFF_TIMER_DURATION);
//      WiFiEventData.timerAPstart.clear();
      break;
    case NetworkMedium_t::NotSet:
      break;
  }
  statusLED(true);
  active_network_medium = new_medium;
#ifndef BUILD_NO_DEBUG
  addLog(LOG_LEVEL_INFO, concat(F("Set Network mode: "), toString(active_network_medium)));
#endif
}

/*********************************************************************************************\
   Ethernet or Wifi Support for ESP32 Build flag FEATURE_ETHERNET
\*********************************************************************************************/

// void NetworkConnectRelaxed() {
//  if (!ESPEasy::net::NetworkConnected())
//  ESPEasy::net::wifi::WiFiConnectRelaxed();
// }

ESPEasy::net::networkIndex_t getNetworkIndex_defaultNetwork()
{
  if (NetworkConnected()) return NETWORK_INDEX_WIFI_STA;
  return ESPEasy::net::INVALID_NETWORK_INDEX;
}

bool      NetworkConnected(bool force) { 
  static bool last_result = false;
  static uint32_t last_check_millis = 0;
  if (force || timePassedSince(last_check_millis) > 50 || last_check_millis == 0) {
    last_check_millis = millis();
    processNetworkEvents();
    last_result = ESPEasy::net::wifi::WiFiConnected();
  }
  return last_result;
}

IPAddress NetworkLocalIP()   { return WiFi.localIP(); }

IPAddress NetworkID()
{
  return NWPlugin::getNetworkID(
    ESPEasy::net::NetworkLocalIP(),
    NetworkSubnetMask());
}

IPAddress NetworkBroadcast()
{
  return NWPlugin::getNetworkBroadcast(
    ESPEasy::net::NetworkLocalIP(),
    NetworkSubnetMask());
}

IPAddress   NetworkSubnetMask()          { return WiFi.subnetMask(); }

bool getNetworkInterfaceIP(ESPEasy::net::networkIndex_t index, IPAddress& ip, IPAddress& subnet)
{
  if (index == NETWORK_INDEX_WIFI_STA) {
    ip     = WiFi.localIP();
    subnet = WiFi.subnetMask();
  } else if (index == NETWORK_INDEX_WIFI_AP) {
    ip     = WiFi.softAPIP();
    subnet = IPAddress(DEFAULT_AP_SUBNET); // As set in doSetAPinternal()
  } else {
    return false;
  }
  return IPAddressSet(ip);
}

IPAddress   NetworkGatewayIP()           { return WiFi.gatewayIP(); }

IPAddress   NetworkDnsIP(uint8_t dns_no) { return WiFi.dnsIP(dns_no); }

MAC_address NetworkMacAddress() {
  MAC_address mac;

  WiFi.macAddress(mac.mac);
  return mac;
}

String NetworkGetHostname() { return String(WiFi.hostname()); }

#if FEATURE_WIFI

MAC_address WifiSoftAPmacAddress() {
  MAC_address mac;

  WiFi.softAPmacAddress(mac.mac);
  return mac;
}

MAC_address WifiSTAmacAddress() {
  MAC_address mac;

  WiFi.macAddress(mac.mac);
  return mac;
}

#endif // if FEATURE_WIFI

} // namespace net
} // namespace ESPEasy

#endif // ifdef ESP8266
