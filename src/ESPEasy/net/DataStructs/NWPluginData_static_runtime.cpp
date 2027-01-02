#include "../DataStructs/NWPluginData_static_runtime.h"

#include "../../../src/Globals/EventQueue.h"
#include "../../../src/Globals/Settings.h"

#include "../../../src/Helpers/ESPEasyMutex.h"
#include "../../../src/Helpers/Networking.h"
#include "../../../src/Helpers/NetworkStatusLED.h"
#include "../../../src/Helpers/StringConverter.h"

#if FEATURE_WIFI
# include "../wifi/ESPEasyWifi.h"
# include "../wifi/ESPEasyWifi_abstracted.h"
#endif // if FEATURE_WIFI

#ifdef ESP32
# include "../../../src/DataTypes/ESPEasy_plugin_functions.h"
# include <esp_netif.h>
# include <freertos/FreeRTOS.h>
#endif // ifdef ESP32


#if FEATURE_MDNS

// #include "../../../src/Helpers/MDNS_Helper.h"
#endif // if FEATURE_MDNS


namespace ESPEasy {
namespace net {

#ifdef ESP32
static portMUX_TYPE deferredEventMux = portMUX_INITIALIZER_UNLOCKED;
#endif

#define CONNECTION_CONSIDERED_STABLE_MSEC    60000
#define CONNECT_TIMEOUT_MAX                  10000 // in milliSeconds

#if FEATURE_NETWORK_TRAFFIC_COUNT

typedef std::map<int, TX_RX_traffic_count> InterfaceTrafficCount_t;

static InterfaceTrafficCount_t interfaceTrafficCount{};

// The traffic is counted from the event task, so access to the map must be protected.
static ESPEasy_Mutex interfaceTrafficCount_mutex;

static void clearInterfaceTrafficCount(int key)
{
  interfaceTrafficCount_mutex.lock();
  interfaceTrafficCount[key].clear();
  interfaceTrafficCount_mutex.unlock();
}

static void tx_rx_event_handler(void *arg, esp_event_base_t event_base,
                                int32_t event_id, void *event_data)
{
  if (event_data == nullptr) { return; }
  ip_event_tx_rx_t *event = (ip_event_tx_rx_t *)event_data;

  if (event->len > 0) {
    const int key = esp_netif_get_netif_impl_index(event->esp_netif);

    interfaceTrafficCount_mutex.lock();

    if (event->dir == ESP_NETIF_TX) {
      interfaceTrafficCount[key]._tx_count += event->len;
      interfaceTrafficCount[key]._tx_packets++;
    } else if (event->dir == ESP_NETIF_RX) {
      interfaceTrafficCount[key]._rx_count += event->len;
      interfaceTrafficCount[key]._rx_packets++;

      /*
          addLog(LOG_LEVEL_INFO, strformat(
                   F("RX: %s key: %d len: %d total: %d"),
                   esp_netif_get_desc(event->esp_netif),
                   key,
                   event->len,
                   interfaceTrafficCount[key]._rx_count
                   ));
       */
    }
    interfaceTrafficCount_mutex.unlock();
  }
}

void NWPluginData_static_runtime::enable_txrx_events()
{
  if (_netif) {
    clearInterfaceTrafficCount(_netif->impl_index());

    if (_netif->netif()) {
      static bool registered_IP_EVENT_TX_RX = false;
      clearInterfaceTrafficCount(esp_netif_get_netif_impl_index(_netif->netif()));
      esp_netif_tx_rx_event_enable(_netif->netif());

      if (!registered_IP_EVENT_TX_RX) {
        esp_event_handler_instance_register(IP_EVENT, IP_EVENT_TX_RX, &tx_rx_event_handler, NULL, &_handler_inst);
        registered_IP_EVENT_TX_RX = true;
      }
      esp_netif_tx_rx_event_enable(_netif->netif());
    }

    //  _netif->netif()->tx_rx_events_enabled = true;
  }
}

bool NWPluginData_static_runtime::getTrafficCount(TX_RX_traffic_count& traffic) const
{
  if (_netif == nullptr) { return false; }
  const int key = _netif->impl_index();

  interfaceTrafficCount_mutex.lock();
  auto it          = interfaceTrafficCount.find(key);
  const bool found = it != interfaceTrafficCount.end();

  if (found) { traffic = it->second; }
  interfaceTrafficCount_mutex.unlock();
  return found;
}

#endif // if FEATURE_NETWORK_TRAFFIC_COUNT

void NWPluginData_static_runtime::clear(networkIndex_t networkIndex)
{
#ifdef ESP32
  portENTER_CRITICAL(&deferredEventMux);
  _deferredEventRead     = 0;
  _deferredEventWrite    = 0;
  _deferredEventOverflow = false;
  portEXIT_CRITICAL(&deferredEventMux);
#endif // ifdef ESP32
  _connectedStats.reset();
  _gotIPStats.reset();
#if FEATURE_USE_IPV6
  _gotIP6Stats.reset();

  // TODO TD-er: Must also clear _gotIP6Events
#endif // if FEATURE_USE_IPV6
  _operationalStats.reset();
#if FEATURE_NETWORK_TRAFFIC_COUNT

  if (_netif) {
    clearInterfaceTrafficCount(_netif->impl_index());
  }
#endif // if FEATURE_NETWORK_TRAFFIC_COUNT

  _networkIndex = networkIndex;
#ifdef ESP32

  if (_netif) {
    if ((_eventInterfaceName.length() == 0) && _netif) {
      _eventInterfaceName = _netif->desc();
      _eventInterfaceName.toUpperCase();
    }
    _enableIPv6 = Settings.EnableIPv6() && Settings.getNetworkEnabled_IPv6(_networkIndex);
  }
  _routePrio = Settings.getRoutePrio_for_network(_networkIndex);

  _dns_cache[0] = INADDR_NONE;
  _dns_cache[1] = INADDR_NONE;
#endif // ifdef ESP32

  _connectionFailures = 0;
  _waitDHCP_sec       = 0;
#ifdef ESP8266
  _associated = false;
#endif // ifdef ESP8266

  _useStaticIP = false;
  _ip          = INADDR_NONE;
  _gateway     = INADDR_NONE;
  _sn          = INADDR_NONE;
  _dns         = INADDR_NONE;
}

#ifdef ESP32

void NWPluginData_static_runtime::queueEvent(DeferredEventType event
# if                                                                     FEATURE_USE_IPV6
                                             , const ip_event_got_ip6_t *ipv6Event
# endif
                                             )
{
  portENTER_CRITICAL(&deferredEventMux);
  const uint8_t nextWrite = (_deferredEventWrite + 1) % DEFERRED_EVENT_QUEUE_SIZE;

  if (nextWrite == _deferredEventRead) {
    _deferredEventOverflow = true;
  } else {
    DeferredEvent& queuedEvent = _deferredEvents[_deferredEventWrite];
    queuedEvent.type = event;
# if FEATURE_USE_IPV6

    if (ipv6Event != nullptr) {
      memcpy(&queuedEvent.ipv6Event, ipv6Event, sizeof(queuedEvent.ipv6Event));
    }
# endif // if FEATURE_USE_IPV6
    _deferredEventWrite = nextWrite;
  }
  portEXIT_CRITICAL(&deferredEventMux);
}

#endif // ifdef ESP32

void NWPluginData_static_runtime::processEvent_and_clear()
{
  processEvents();
  clear();
}

bool NWPluginData_static_runtime::operational() const
{
  if (!Settings.getNetworkEnabled(_networkIndex)) { return false; }

  if (_isAP) {
    return ESPEasy::net::wifi::wifiAPmodeActivelyUsed();
  }
  return connected() && hasIP();

  // FIXME TD-er: WiFi STA keeps reporting it is
  // connected and has IP even after call to networkdisable,1
}

bool NWPluginData_static_runtime::waitingForDHCP() const
{
  if (_isAP || _useStaticIP || hasIP()) { return false; }
#ifdef ESP32
  return _connectedStats.isOn() && NWPlugin::isFlagSet(NWPlugin::NetforkFlags::DHCP_client, _netif);
#endif // ifdef ESP32
#ifdef ESP8266

  // N.B. On ESP8266 connected() is only true when it also has an IP,
  // and processEvents() updates _connectedStats accordingly.
  return _associated;
#endif // ifdef ESP8266
}

void NWPluginData_static_runtime::processEvents()
{
#ifdef ESP32

  if (_netif == nullptr) { return; }

  bool eventQueueOverflow = false;

  for (;;) {
    DeferredEvent event;
    bool haveEvent = false;
    portENTER_CRITICAL(&deferredEventMux);

    if (_deferredEventRead != _deferredEventWrite) {
      event              = _deferredEvents[_deferredEventRead];
      _deferredEventRead = (_deferredEventRead + 1) % DEFERRED_EVENT_QUEUE_SIZE;
      haveEvent          = true;
    }
    eventQueueOverflow     = eventQueueOverflow || _deferredEventOverflow;
    _deferredEventOverflow = false;
    portEXIT_CRITICAL(&deferredEventMux);

    if (!haveEvent) { break; }

    switch (event.type)
    {
      case DeferredEventType::Started:
        mark_start();
        break;
      case DeferredEventType::Stopped:
        mark_stop();
        break;
      case DeferredEventType::Connected:
        mark_connected();
        break;
      case DeferredEventType::Disconnected:
        mark_disconnected();
        break;
      case DeferredEventType::GotIP:
        mark_got_IP();
        break;
      case DeferredEventType::LostIP:
        mark_lost_IP();
        break;
# if FEATURE_USE_IPV6
      case DeferredEventType::GotIPv6:
        mark_got_IPv6(&event.ipv6Event);
        break;
# else // if FEATURE_USE_IPV6
      case DeferredEventType::GotIPv6:
        break;
# endif // if FEATURE_USE_IPV6
      case DeferredEventType::WiFiOffLog:
        addLog(LOG_LEVEL_INFO, F("WIFI_OFF"));
        break;
      case DeferredEventType::WiFiReadyLog:
        addLog(LOG_LEVEL_INFO, F("WIFI_READY"));
        break;
      case DeferredEventType::WiFiScanDoneLog:
        addLog(LOG_LEVEL_INFO, F("SCAN_DONE"));
        break;
      case DeferredEventType::WiFiAuthmodeChangeLog:
        addLog(LOG_LEVEL_INFO, F("STA_AUTHMODE_CHANGE"));
        break;
      case DeferredEventType::APStarted:
        mark_start();

        if (hasIP()) {
          mark_got_IP();
        }
        break;
      case DeferredEventType::APStationDisconnected:
# if FEATURE_WIFI

        if (!ESPEasy::net::wifi::wifiAPmodeActivelyUsed()) {
          mark_disconnected();
        }
# endif // if FEATURE_WIFI
        break;
      case DeferredEventType::APStationIPAssigned:

        if (!_gotIPStats.isOn() && hasIP()) {
          mark_got_IP();
        }
        break;
      case DeferredEventType::APStationConnectedLog:
        # ifndef BUILD_NO_DEBUG

        if (loglevelActiveFor(LOG_LEVEL_DEBUG)) {
          addLog(LOG_LEVEL_DEBUG, F("AP_STACONNECTED"));
        }
        # endif // ifndef BUILD_NO_DEBUG
        break;
      case DeferredEventType::APStationDisconnectedLog:
        # ifndef BUILD_NO_DEBUG

        if (loglevelActiveFor(LOG_LEVEL_DEBUG)) {
          addLog(LOG_LEVEL_DEBUG, F("AP_STADISCONNECTED"));
        }
        # endif // ifndef BUILD_NO_DEBUG
        break;
      case DeferredEventType::APStationIPAssignedLog:
        # ifndef BUILD_NO_DEBUG

        if (loglevelActiveFor(LOG_LEVEL_DEBUG)) {
          addLog(LOG_LEVEL_DEBUG, F("AP_STAIPASSIGNED"));
        }
        # endif // ifndef BUILD_NO_DEBUG
        break;
      case DeferredEventType::APGotIPv6Log:
        # ifndef BUILD_NO_DEBUG

        if (loglevelActiveFor(LOG_LEVEL_DEBUG)) {
          addLog(LOG_LEVEL_DEBUG, F("AP_GOT_IP6"));
        }
        # endif // ifndef BUILD_NO_DEBUG
        break;
    }
  }

  if (eventQueueOverflow) {
    addLog(LOG_LEVEL_ERROR, F("Network event queue overflow"));
  }
#endif // ifdef ESP32

  // TD-er: Just set these just to be sure we didn't miss any events.
  _connectedStats.set(connected());

  //  _gotIPStats.set(hasIP());
#if FEATURE_USE_IPV6

  //  _gotIP6Stats.set(hasIPv6());
#endif // if FEATURE_USE_IPV6

  if (_gotIPStats.changedSinceLastCheck_and_clear()) {
#ifdef ESP32

    if (loglevelActiveFor(LOG_LEVEL_INFO) && _netif) {
      auto ip = _netif->localIP();

      if (IPAddressSet(ip)) {
        addLog(LOG_LEVEL_INFO, strformat(
                 F("%s: Got IP: %s/%d GW: %s"),
                 _eventInterfaceName.c_str(),
                 ip.toString().c_str(),
                 _netif->subnetCIDR(),
                 _netif->gatewayIP().toString().c_str()
                 ));
      }
    }
#endif // ifdef ESP32
#ifdef ESP8266
  # ifndef BUILD_NO_DEBUG

    if (_isAP) {
      addLog(LOG_LEVEL_INFO, F("AP: Got IP"));
    }
    else {
      addLog(LOG_LEVEL_INFO, concat(
               F("STA: Got IP "),
               WiFi.localIP().toString()));
    }
  # endif // ifndef BUILD_NO_DEBUG
#endif // ifdef ESP8266
#if FEATURE_MDNS

    //    update_mDNS();
#endif // if FEATURE_MDNS
  }

#if FEATURE_USE_IPV6

  if (_gotIP6Stats.changedSinceLastCheck_and_clear()) {
    for (uint8_t i = 0; i < NR_ELEMENTS(_gotIP6Events); ++i) {
      ip_event_got_ip6_t ip6Event;
      memcpy(&ip6Event, &_gotIP6Events[i], sizeof(ip_event_got_ip6_t));
      memset(&_gotIP6Events[i], 0, sizeof(ip_event_got_ip6_t));

      if (loglevelActiveFor(LOG_LEVEL_INFO) && (ip6Event.esp_netif != nullptr)) {
        esp_ip6_addr_type_t addr_type    = esp_netif_ip6_get_addr_type(&ip6Event.ip6_info.ip);
        static const char  *addr_types[] = { "UNKNOWN", "GLOBAL", "LINK_LOCAL", "SITE_LOCAL", "UNIQUE_LOCAL", "IPV4_MAPPED_IPV6" };

        if (addr_type < NR_ELEMENTS(addr_types)) {
          addLog(LOG_LEVEL_INFO, strformat(
                   F("%s: Got IPv6: IP Index: %d, Type: %s, Zone: %d, Address: " IPV6STR),
                   _eventInterfaceName.c_str(),
                   ip6Event.ip_index,
                   addr_types[addr_type],
                   ip6Event.ip6_info.ip.zone,
                   IPV62STR(ip6Event.ip6_info.ip)
                   ));
        }
      }
    }
# if FEATURE_MDNS

    //    update_mDNS();
# endif // if FEATURE_MDNS
  }
#endif // if FEATURE_USE_IPV6

# ifndef BUILD_NO_DEBUG
  const bool connected_changed        = _connectedStats.changedSinceLastCheck_and_clear();
  const bool establishConnect_changed = _establishConnectStats.changedSinceLastCheck_and_clear();
  if (connected_changed)
  {
    if (_connectedStats.isSet()) {
      if (_connectedStats.isOn()) {
        log_connected();

        //    _establishConnectStats.resetCount();
      } else {
        log_disconnected();
      }
    }
  }
#endif

  _operationalStats.set(operational());

  if (_operationalStats.changedSinceLastCheck_and_clear()) {
#if FEATURE_NETWORK_TRAFFIC_COUNT

    if (_operationalStats.isOn()) {
      enable_txrx_events();
    }
#endif // if FEATURE_NETWORK_TRAFFIC_COUNT

#ifdef ESP8266

    if (!_isAP) {
      // Check for priority changes on ESP8266 is essentially a check to see
      // if we were connected via WiFi or not.
      // So we can call priority route changed here
      String dummy;
      ESPEasy::net::NWPluginCall(NWPlugin::Function::NWPLUGIN_PRIORITY_ROUTE_CHANGED, 0, dummy);
    }
#endif // ifdef ESP8266

    // Send out event
    if (Settings.UseRules && _eventInterfaceName.length())
    {
      if (_operationalStats.isOn()) {
        eventQueue.addDeDup(concat(_eventInterfaceName, F("#Connected")), true);
      } else if (_operationalStats.isOff()) {
        eventQueue.addDeDup(concat(_eventInterfaceName, F("#Disconnected")), true);
      }
    }
    statusLED(true);
  }

  if (_startStopStats.changedSinceLastCheck_and_clear() && Settings.UseRules) {
    if (_startStopStats.isOn()) {
      eventQueue.addDeDup(concat(_eventInterfaceName, F("#Enabled")), true);
    } else if (_startStopStats.isOff()) {
      eventQueue.addDeDup(concat(_eventInterfaceName, F("#Disabled")), true);
    }
  }
}

bool NWPluginData_static_runtime::setStaticIP(const IPAddress& ip, const IPAddress& gateway, const IPAddress& subnetmask,
                                              const IPAddress& dns)
{
  _useStaticIP = IPAddressSet(ip) && IPAddressSet(gateway) && IPAddressSet(subnetmask);
  _ip          = ip;
  _gateway     = gateway;
  _sn          = subnetmask;
  _dns         = dns;
#ifdef ESP32

  if (_useStaticIP) {
    _dns_cache[0] = dns;
    _dns_cache[1] = INADDR_NONE;
  }
#endif // ifdef ESP32
  return _useStaticIP;
}

String NWPluginData_static_runtime::statusToString() const
{
  String log;

  if (connected()) {
    log += F("Conn. ");
  }

  if (hasIP()) {
    log += F("IP ");

    if (_useStaticIP) { log += F("(static) "); }
  }

  if (operational()) {
    log += F("Init");
  }

  if (log.isEmpty()) { log = F("DISCONNECTED"); }
  return log;
}

bool NWPluginData_static_runtime::stableConnection() const
{
  return _connectedStats.isOn() && _connectedStats.getLastOnDuration_ms() > CONNECTION_CONSIDERED_STABLE_MSEC;
}

uint32_t NWPluginData_static_runtime::getSuggestedTimeout(
  int      index,
  uint32_t minimum_timeout) const
{
  auto it = _connectDurations.find(index);

  if (it == _connectDurations.end()) {
    // Store the suggested timeout as negative value,
    // to make clear it was last suggested, but not yet confirmed.
    _connectDurations[index] = -3 * minimum_timeout;
    return 3 * minimum_timeout;
  }
  const uint32_t returnvalue = constrain(std::abs(3 * it->second), minimum_timeout, CONNECT_TIMEOUT_MAX);

  if (it->second < 0) {
    _connectDurations[index] = -1 * returnvalue;
  } else {
    _connectDurations[index] = returnvalue;
  }
  return returnvalue;
}

void NWPluginData_static_runtime::markConnectionSuccess(
  int      index,
  uint32_t duration_ms) const
{
  auto it = _connectDurations.find(index);

  if ((it == _connectDurations.end()) || (it->second < 0)) { _connectDurations[index] = duration_ms; }

  // Apply some slight filtering so we won't get into trouble when a connection suddenly was faster.
  _connectDurations[index] += 2 * duration_ms;
  _connectDurations[index] /= 3;

  if (_connectionFailures > 0) {
    --_connectionFailures;
  }
}

void NWPluginData_static_runtime::markPublishSuccess() const
{
  if (_connectionFailures > 0) {
    --_connectionFailures;
  }
}

void NWPluginData_static_runtime::markConnectionFailed(int index) const
{
  ++_connectionFailures;
}

} // namespace net
} // namespace ESPEasy
