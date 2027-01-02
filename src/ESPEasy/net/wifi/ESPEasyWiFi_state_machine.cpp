#include "../wifi/ESPEasyWiFi_state_machine.h"
#include "ESPEasy/net/wifi/WiFi_STA_State.h"

#if FEATURE_WIFI

# include "../../../src/ESPEasyCore/ESPEasy_Log.h"
# include "../../../src/Globals/ESPEasy_Scheduler.h"
# include "../../../src/Globals/RTC.h"
# include "../../../src/Globals/SecuritySettings.h"
# include "../../../src/Globals/Settings.h"
# include "../../../src/Helpers/StringGenerator_WiFi.h"

# include "../ESPEasyNetwork.h" // for setNetworkMedium, however this should not be part of the WiFi code
# include "../Globals/WiFi_AP_Candidates.h"
# include "../wifi/ESPEasyWifi.h"
# include "../wifi/ESPEasyWifi_abstracted.h"
# ifdef ESP8266
#  include "../wifi/ESPEasyWiFi_STA_Event_ESP8266.h"
# endif


namespace ESPEasy {
namespace net {
namespace wifi {

# ifdef ESP8266
    # define WIFI_STATE_MACHINE_STA_CONNECTING_TIMEOUT   30000
    # define WIFI_STATE_MACHINE_STA_AP_SCANNING_CHANNEL_TIMEOUT 1000
# else
    # define WIFI_STATE_MACHINE_STA_CONNECTING_TIMEOUT   10000
    # define WIFI_STATE_MACHINE_STA_AP_SCANNING_CHANNEL_TIMEOUT 500
# endif
    # define WIFI_STATE_MACHINE_STA_AP_SCANNING_TIMEOUT  10000
    # define WIFI_STATE_MACHINE_STA_SCANNING_TIMEOUT     10000
    # define WIFI_STATE_MACHINE_AP_ONLY_TIMEOUT          60000

    # define WIFI_STATE_MACHINE_STA_CONNECTED_STABLE     300000 // 5 minutes

void ESPEasyWiFi_t::setup() {
  if (!Settings.getNetworkEnabled(NETWORK_INDEX_WIFI_STA)) { return; }

  WiFi_AP_Candidates.clearCache();
  WiFi_AP_Candidates.load_knownCredentials();

  // TODO TD-er: Must maybe also call 'disable()' first?

  // TODO TD-er: Load settings

  // TODO TD-er: Check if settings have changed.

  if (_disabledAtBoot) {
    disable();
    return;
  }

  if (WiFi_pre_setup()) { begin(); }
}

void ESPEasyWiFi_t::enable()  {}

void ESPEasyWiFi_t::disable() { setState(WiFi_STA_State_e::Disabled, 0); }

void ESPEasyWiFi_t::begin()   {
  if (connected()) {
    setState(WiFi_STA_State_e::STA_Connected);
  } else {
    setState(WiFi_STA_State_e::STA_Initializing, 100);
  }
}

void ESPEasyWiFi_t::loop_internal()
{
#ifdef ESP8266
  ESPEasyWiFi_STA_EventHandler::processEvents();
#endif

  /*
     if ((_state != WiFi_STA_State_e::Disabled) &&
        (getWiFi_STA_NWPluginData_static_runtime() == nullptr)) {
      setState(WiFi_STA_State_e::Disabled, 100);
      return;
     }
   */

  const bool stateTimeoutReached = _state_timeout.isSet() && _state_timeout.timeReached();

  if ((_state != WiFi_STA_State_e::TimeOut) && stateTimeoutReached) {
    // TODO TD-er: Must perhaps check what action was pending and act on it?
    if (_state == WiFi_STA_State_e::Disabled) {
      setState(WiFi_STA_State_e::STA_Initializing, 100);
      return;
    }

    if (_state == WiFi_STA_State_e::STA_Connected) {
      setState(WiFi_STA_State_e::STA_Connected_Stable);
      return;
    }

    if ((_state == WiFi_STA_State_e::STA_Connecting) ||
        (_state == WiFi_STA_State_e::STA_Reconnecting)) {
      auto wifi_STA_data = getWiFi_STA_NWPluginData_static_runtime();

      if (wifi_STA_data && wifi_STA_data->waitingForDHCP() &&
          !NetworkDHCPrestartNeeded(wifi_STA_data->_waitDHCP_sec)) {
        // Connected to AP, keep connection while NetworkDHCPWatchdog() retries DHCP
        _state_timeout.setMillisFromNow(1000);
        return;
      }
    }
    setState(WiFi_STA_State_e::TimeOut, 100);
    return;
  }

  switch (_state)
  {
    case WiFi_STA_State_e::Disabled:
      // Do nothing here, as the device is disabled.
      break;

    case WiFi_STA_State_e::TimeOut:
      // We always go from TimeOut to Disabled.
      // Called this from the loop() to prevent recursive calls to setState
      setState(WiFi_STA_State_e::Disabled, 100);
      break;

    case WiFi_STA_State_e::STA_Initializing:
      WiFi_AP_Candidates.purge_expired();

      if (connected()) {
        setState(WiFi_STA_State_e::STA_Connected);
        break;
      }

      if (WiFi_AP_Candidates.hasScanned() && !WiFi_AP_Candidates.hasCandidateCredentials()) {
        // We don't have any credentials and we do have some scanned, so we are prepared for setup.
        // However we don't need to quickly switch between Disabled and STA_Initializing, thus set to 10 sec.
        setState(WiFi_STA_State_e::Disabled, 10000);
        break;
      }

      if (getWiFi_STA_NWPluginData_static_runtime() == nullptr) {
        Scheduler.setNetworkInitTimer(0, NETWORK_INDEX_WIFI_STA);
      }

      if (getWiFi_STA_NWPluginData_static_runtime() != nullptr) {
        // This is where we decide what to do next:
        // - Reconnect
        // - Scan
        //
        // Do we have candidate to connect to ?
        if (WiFi_AP_Candidates.hasNextCandidate()) {
          setState(WiFi_STA_State_e::STA_Connecting, WIFI_STATE_MACHINE_STA_CONNECTING_TIMEOUT);
          break;
        }

        // No known candidates, so need to scan first.
        if (WifiIsAP(WiFi.getMode())) {
#ifdef ESP8266
          // Keep the fallback AP available while scanning, and avoid restarting it
          // after every scan with no matching candidate.
          setState(WiFi_STA_State_e::STA_AP_Scanning, WIFI_STATE_MACHINE_STA_AP_SCANNING_TIMEOUT);
          break;
#else
          if (WiFi.softAPgetStationNum()) {
            // TODO TD-er: Must check if any client is connected.
            // If not, then we can disable AP mode and switch to WiFi_STA_State_e::STA_Scanning
            setState(WiFi_STA_State_e::STA_AP_Scanning, WIFI_STATE_MACHINE_STA_AP_SCANNING_TIMEOUT);
            break;
          } else {
            setAP(false);
            // TODO TD-er: Must also turn back on when we're done scanning?
          }
#endif
        }
        setState(WiFi_STA_State_e::STA_Scanning, WIFI_STATE_MACHINE_STA_SCANNING_TIMEOUT);
      }
      break;

    case WiFi_STA_State_e::STA_Scanning:
    case WiFi_STA_State_e::STA_AP_Scanning:
    {
      // -1 if scan not finished
      auto scanCompleteStatus = WiFi_AP_Candidates.scanComplete();

      // Check if scanning is finished
      // When scanning per channel, call for scanning next channel
      if (scanCompleteStatus >= 0) {
        # ifndef BUILD_NO_DEBUG
        const int scanResultCount =
        #endif // ifndef BUILD_NO_DEBUG
        WiFi.scanComplete();
        WiFi_AP_Candidates.load_knownCredentials();
        WiFi_AP_Candidates.process_WiFiscan();
# ifndef BUILD_NO_DEBUG
        const int scanCount = scanResultCount > 0 ? scanResultCount : 0;
        if (_state == WiFi_STA_State_e::STA_Scanning) {
          addLog(LOG_LEVEL_INFO, strformat(
                   F("WiFi : Scan done, found %d APs"),
                   scanCount));
        } else {
          addLog(LOG_LEVEL_INFO, strformat(
                   F("WiFi : Scan channel %d done, found %d APs"),
                   _scan_channel,
                   scanCount));
        }
# endif // ifndef BUILD_NO_DEBUG

        if (_state == WiFi_STA_State_e::STA_AP_Scanning) {
          ++_scan_channel;

          // TODO TD-er: What to do with 5 GHz WiFi?
          if (_scan_channel > 14) {
            _scan_channel = 0;
            _scanCompleted = true;

            // "Scan Success"
            setState(WiFi_STA_State_e::STA_Initializing);
          }
          else {
            setState(
              WiFi_STA_State_e::STA_AP_Scanning,
              WIFI_STATE_MACHINE_STA_AP_SCANNING_CHANNEL_TIMEOUT);
          }
        } else {
          _scanCompleted = true;
          // "Scan Success"
          setState(WiFi_STA_State_e::STA_Initializing);
        }
      } else if (scanCompleteStatus == -2) { // WIFI_SCAN_FAILED
        addLog(LOG_LEVEL_ERROR, F("WiFi : Scan failed"));
        _scanCompleted = true;

        //        WiFi.scanDelete();
        setState(WiFi_STA_State_e::TimeOut, 1000);
      }
      break;
    }

    case WiFi_STA_State_e::STA_Connecting:
    case WiFi_STA_State_e::STA_Reconnecting:
    {
      // Check if (re)connecting has finished
      auto wifi_STA_data = getWiFi_STA_NWPluginData_static_runtime();

      if (wifi_STA_data) {
        wifi_STA_data->processEvents();
      }


      const auto staState = getSTA_connected_state();

      if (staState == STA_connected_state::Connected) {
        setState(WiFi_STA_State_e::STA_Connected);
# ifdef ESP8266
      } else if ((staState == STA_connected_state::Error_Not_Found) ||
                 (staState == STA_connected_state::Error_Connect_Failed)) {
        setState(WiFi_STA_State_e::TimeOut, 100);
# endif
      }

      break;
    }

    case WiFi_STA_State_e::STA_Connected:
    case WiFi_STA_State_e::STA_Connected_Stable:

      // Check if still connected
      if (getSTA_connected_state() != STA_connected_state::Connected) {
        // "Disconnect"

        auto wifi_STA_data = getWiFi_STA_NWPluginData_static_runtime();

        if (wifi_STA_data) {
          wifi_STA_data->mark_disconnected();
        }

        if (WiFi.status() == WL_CONNECTED) {
          doWiFiDisconnect();
        }

        if (wifi_STA_data) {
          wifi_STA_data->processEvents();
        }

        if (WiFi_AP_Candidates.hasCandidates()) {
          setState(WiFi_STA_State_e::STA_Reconnecting, WIFI_STATE_MACHINE_STA_CONNECTING_TIMEOUT);
        } else {
          setState(WiFi_STA_State_e::TimeOut, 100);
        }
      } else {
        // Else mark last timestamp seen as connected
        _last_seen_connected.setNow();

        # if FEATURE_SET_WIFI_TX_PWR
        if (!_last_TX_pwr_update.isSet() ||
            _last_TX_pwr_update.timeoutReached(1000)) {
          _last_TX_pwr_update.setNow();
          SetWiFiTXpower();
        }
        # endif
      }
      break;
  }

#ifdef ESP8266
  // Check if we need to start AP
  // Flag captive portal in webserver and/or whether we might be in setup mode
  if (!connected() && shouldStartAP_fallback() && !WifiIsAP(WiFi.getMode()))
  {
    if (getWiFi_AP_NWPluginData_static_runtime() != nullptr) {
      setAPinternal(true);
    } else {
      Scheduler.setNetworkInitTimer(0, NETWORK_INDEX_WIFI_AP);
    }
  }
#endif
}

void ESPEasyWiFi_t::loop()
{
  if (_inLoop) { return; }
  _inLoop = true;
  loop_internal(); // current body, which has several early returns
  _inLoop = false;
}

bool ESPEasyWiFi_t::connected() const
{
  return getSTA_connected_state() == STA_connected_state::Connected;
}

void ESPEasyWiFi_t::disconnect() { doWiFiDisconnect(); }

void ESPEasyWiFi_t::setState(WiFi_STA_State_e newState, uint32_t timeout) {
  if (newState == _state && 
      newState != WiFi_STA_State_e::STA_AP_Scanning) { return; }

  const WiFi_STA_State_e oldState = _state;

  // Need to set the newState first as some of the functions below will call
  // setState, causing a loop, or calling to change state multiple times.

  auto wifi_STA_data = getWiFi_STA_NWPluginData_static_runtime();

  if (timeout == 0)
  {
    _state_timeout.clear();

  } else {
    _state_timeout.setMillisFromNow(timeout);
  }

  _last_state_change.setNow();
  _state = newState;

  // # ifndef BUILD_NO_DEBUG

  if (loglevelActiveFor(LOG_LEVEL_INFO)) {
    addLog(
      LOG_LEVEL_INFO,
      concat(F("WiFi : Set state from: "), toString(oldState)) +
      concat(F(" to: "),                   toString(newState)) +
      concat(F(" timeout: "),              timeout));
  }

  // # endif // ifndef BUILD_NO_DEBUG

  if ((oldState == WiFi_STA_State_e::STA_AP_Scanning) ||
      (oldState == WiFi_STA_State_e::STA_Scanning))
  {
    WiFi_AP_Candidates.load_knownCredentials();
    WiFi_AP_Candidates.process_WiFiscan();
  }

  // Make sure not to call setState from this function
  // This may cause quite a lot of recursive calls.

  switch (newState)
  {
    case WiFi_STA_State_e::Disabled:
      // TODO TD-er: Maybe call scheduler?
      //  if (WifiIsSTA(WiFi.getMode()))
      //    Scheduler.setNetworkExitTimer(0, NETWORK_INDEX_WIFI_STA);
      WifiDisconnect();
      setSTA(false);
# ifdef ESP8266

      // The disconnect event may be missed when WiFi is turned off
      if (wifi_STA_data) {
        wifi_STA_data->mark_disconnected();
      }
# endif // ifdef ESP8266
      break;

    case WiFi_STA_State_e::TimeOut:
    {

      if ((oldState == WiFi_STA_State_e::STA_Connecting) ||
          (oldState == WiFi_STA_State_e::STA_Reconnecting)) {
        // "(Re)connect Fail"
        if (wifi_STA_data && wifi_STA_data->waitingForDHCP()) {
          // Only DHCP failed, so don't blame the AP or count towards starting AP fallback
          wifi_STA_data->_waitDHCP_sec = 0;

          if (_connect_attempt > 0) { --_connect_attempt; }
        } else if (_connectAttemptStarted) {
          WiFi_AP_Candidates.markCurrentConnectionFailed();
        }
        _connectAttemptStarted = false;

        if (wifi_STA_data) {
          wifi_STA_data->mark_connect_failed();
        }
      } else if ((oldState == WiFi_STA_State_e::STA_Scanning) ||
                 (oldState == WiFi_STA_State_e::STA_AP_Scanning)) {
        // "Scan Fail"
      }

      // TODO TD-er: Handle "Scan Fail" and "Init STA Fail"
      // For "Scan Fail" set state to Disabled, with some timeout?
      // Do we also need to turn off WiFi STA after successful scan?
      break;
    }
    case WiFi_STA_State_e::STA_Initializing:
      /*
            if (getWiFi_STA_NWPluginData_static_runtime() == nullptr) {
              Scheduler.setNetworkInitTimer(0, NETWORK_INDEX_WIFI_STA);
            }
            _state_timeout.setMillisFromNow(Settings.getNetworkInterfaceStartupDelay(NETWORK_INDEX_WIFI_STA) + 100);
       */
      break;
    case WiFi_STA_State_e::STA_AP_Scanning:

      // Start scanning per channel
      if (_scan_channel == 0) { _scan_channel = 1; }

    // fall through
    case WiFi_STA_State_e::STA_Scanning:
      // Start scanning
      startScanning();
      break;
    case WiFi_STA_State_e::STA_Connecting:
    case WiFi_STA_State_e::STA_Reconnecting:

      // Start connecting
      ++_connect_attempt;

      if (!connectSTA()) {
        // TODO TD-er: Must keep track of failed attempts and start AP when either no credentials present or nr. of attempts failed > some
        // threshold.
        addLog(LOG_LEVEL_ERROR, F("WiFi : Connect STA failed"));
        setState(WiFi_STA_State_e::TimeOut, 100);
      }
      break;

    case WiFi_STA_State_e::STA_Connected:
    {
      _scanCompleted = false;
# ifdef ESP32

      // FIXME TD-er: Must move to ESP32-specific cpp file
      // WiFi.STA.setDefault();
# endif // ifdef ESP32

      _connect_attempt = 0;
      _connectAttemptStarted = false;
      _last_seen_connected.setNow();
      _state_timeout.setMillisFromNow(WIFI_STATE_MACHINE_STA_CONNECTED_STABLE);

      if (wifi_STA_data) {
        wifi_STA_data->mark_connected();
      }
      WiFi_AP_Candidates.markCurrentConnection(false);

      /*
         if (Settings.UseRules)
         {
         eventQueue.addDeDup(F("WiFi#Connected"));
         }
         statusLED(true);
       */
      break;
    }
    case WiFi_STA_State_e::STA_Connected_Stable:
      _state_timeout.clear();
      WiFi_AP_Candidates.markCurrentConnection(true);
      break;
  }


  if (wifi_STA_data) {
    wifi_STA_data->processEvents();
  }
}

void ESPEasyWiFi_t::checkConnectProgress() {}

void ESPEasyWiFi_t::startScanning()
{
  _scanCompleted = false;
  _state = _scan_channel == 0 ? WiFi_STA_State_e::STA_Scanning : WiFi_STA_State_e::STA_AP_Scanning;
  setSTA(true);
  WifiScan(true, _scan_channel);
  _last_state_change.setNow();
}

bool ESPEasyWiFi_t::connectSTA()
{
  _connectAttemptStarted = false;
  auto wifi_STA_data = getWiFi_STA_NWPluginData_static_runtime();

  if (!wifi_STA_data) { return false; }

  // Make sure the timer is set to off.
  // TODO TD-er: Should we check to see if it is still on and then do what????
  wifi_STA_data->_establishConnectStats.setOff();

  if (!WiFi_AP_Candidates.hasCandidateCredentials())
  {
    /*
        if (!WiFiEventData.warnedNoValidWiFiSettings)
        {
          addLog(LOG_LEVEL_ERROR, F("WIFI : No valid wifi settings"));
          WiFiEventData.warnedNoValidWiFiSettings = true;
        }
        wifi_STA_data->_establishConnectStats.clear();

        //    WiFiEventData.last_wifi_connect_attempt_moment.clear();
        //    _connect_attempt     = 1;
        WiFiEventData.wifiConnectAttemptNeeded = false;
     */

    // No need to wait longer to start AP mode.
    if (!Settings.DoNotStartAPfallback_ConnectFail())
    {
      // Scheduler.setNetworkInitTimer(0, NETWORK_INDEX_WIFI_AP);
    }
    return false;
  }

  /*
     if (WiFiEventData.lastDisconnectReason != WIFI_DISCONNECT_REASON_UNSPECIFIED) {
   # ifndef BUILD_NO_DEBUG
      addLog(LOG_LEVEL_INFO, concat(
               F("WiFi : Disconnect reason: "),
               getWiFi_disconnectReason_str()));
   # endif // ifndef BUILD_NO_DEBUG
      WiFiEventData.processedDisconnect = true;
     }

     WiFiEventData.warnedNoValidWiFiSettings = false;
   */
  if (!WiFi_pre_STA_setup()) { return false; }
# if defined(ESP8266)
  WiFi.hostname(NetworkCreateRFCCompliantHostname().c_str());

# endif // if defined(ESP8266)
# if defined(ESP32)

  //  WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
# endif // if defined(ESP32)
  doSetConnectionSpeed();

  # ifdef ESP8266
  if ((_state == WiFi_STA_State_e::STA_Reconnecting) &&
      (getWiFi_disconnectReason() == WIFI_DISCONNECT_REASON_ASSOC_LEAVE)) {
    if (!prepareWiFi()) { return false; }

    wifi_STA_data->mark_begin_establish_connection();

    if (WiFi.reconnect()) {
      _connectAttemptStarted = true;
      return true;
    }

    wifi_STA_data->_establishConnectStats.setOff();
  }
  # endif // ifdef ESP8266

  // Start the process of connecting or starting AP
  if (!WiFi_AP_Candidates.getNext(true))
  {
    return false;
  }

  const WiFi_AP_Candidate candidate = WiFi_AP_Candidates.getCurrent();
# ifndef BUILD_NO_DEBUG

  if (loglevelActiveFor(LOG_LEVEL_INFO)) {
    addLogMove(LOG_LEVEL_INFO, strformat(
                 F("WIFI : Connecting %s attempt #%u"),
                 candidate.toString().c_str(),
                 wifi_STA_data->_establishConnectStats.getCycleCount() + 1));
  }
# endif // ifndef BUILD_NO_DEBUG

  // WiFiEventData.markWiFiBegin();

  if (!prepareWiFi()) { return false; }

  setNetworkMedium(NetworkMedium_t::WIFI);

# if FEATURE_SET_WIFI_TX_PWR
  float tx_pwr = 0; // Will be set higher based on RSSI when needed.
  // FIXME TD-er: Must check wifi_STA_data->_establishConnectStats.getCycleCount() to increase TX power

  if (Settings.UseMaxTXpowerForSending()) {
    tx_pwr = Settings.getWiFi_TX_power();
  }
  SetWiFiTXpower(tx_pwr, candidate.rssi);
# endif // if FEATURE_SET_WIFI_TX_PWR

  // Start connect attempt now, so no longer needed to attempt new connection.
  //    WiFiEventData.wifiConnectAttemptNeeded = false;

  //    WiFiEventData.wifiConnectInProgress    = true;
  const String key = WiFi_AP_CandidatesList::get_key(candidate.index);

# if FEATURE_USE_IPV6

  if (Settings.EnableIPv6()) {
    WiFi.enableIPv6(true);
  }
# endif // if FEATURE_USE_IPV6

# ifdef ESP32

  if (Settings.IncludeHiddenSSID()) {
    doSetWiFiCountryPolicyManual();
  }
# endif // ifdef ESP32
# ifdef ESP8266
  doWiFiDisconnectBeforeConnect();
  delay(100);
  wifi_STA_data->mark_begin_establish_connection();
# else
  doWiFiDisconnect();
  delay(100);
  if (!doSetSTA(true)) { return false; }
  wifi_STA_data->mark_begin_establish_connection();
# endif

  _connectAttemptStarted = true;

  if (candidate.bits.isHidden /*&& Settings.HiddenSSID_SlowConnectPerBSSID()*/) {
    //      WiFi.disconnect(false, true);
# ifdef ESP32
    WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
    WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
# endif // ifdef ESP32
    WiFi.begin(candidate.ssid.c_str(), key.c_str(), candidate.channel, candidate.bssid.mac);
          // If the ssid returned from the scan is empty, it is a hidden SSID
      // it appears that the WiFi.begin() function is asynchronous and takes
      // additional time to connect to a hidden SSID. Therefore a delay of 1000ms
      // is added for hidden SSIDs before calling WiFi.status()
//      delay(1000);
  } else {
    const bool useQuickConnect = candidate.allowQuickConnect();

    if (useQuickConnect) {
      # ifdef ESP32
      WiFi.setScanMethod(WIFI_FAST_SCAN);
      # endif
      WiFi.begin(candidate.ssid.c_str(), key.c_str(), candidate.channel, candidate.bssid.mac);
    } else {
      # ifdef ESP32
      WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
      WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
      # endif // ifdef ESP32
      WiFi.begin(candidate.ssid.c_str(), key.c_str());
    }
  }

      // Always wait for a second
//    WiFi.waitForConnectResult(1000); // https://github.com/arendst/Tasmota/issues/14985

  return true;
}

bool ESPEasyWiFi_t::shouldStartAP_fallback() const
{
  if (!Settings.getNetworkInterface_isFallback(NETWORK_INDEX_WIFI_AP)) { return false; }


  if (Settings.APfallback_autostart_max_uptime_m() != 0) {
    if ((Settings.APfallback_autostart_max_uptime_m() * 60000) < millis()) {
      return false;
    }
  }

  if (Settings.StartAPfallback_NoCredentials() && !SecuritySettings.hasWiFiCredentials()) {
    return true;
  }

  if (!SecuritySettings.hasWiFiCredentials()) {
    return false;
  }

  if (Settings.DoNotStartAPfallback_ConnectFail()) {
    return false;
  }

  if ((_state == WiFi_STA_State_e::STA_Connecting) ||
      (_state == WiFi_STA_State_e::STA_Reconnecting)) {
    return false;
  }

  if (_scanCompleted && !WiFi_AP_Candidates.hasCandidates()) {
    return true;
  }

  return (Settings.ConnectFailRetryCount > 0) &&
         (_connect_attempt > Settings.ConnectFailRetryCount);
}

bool ESPEasyWiFi_t::shouldRedirectTo_setup() const
{
  if (!Settings.ApCaptivePortal()) { return false; }

  if (Settings.StartAPfallback_NoCredentials()
      && !WiFi_AP_Candidates.hasCandidateCredentials()

      //  && !SecuritySettings.hasWiFiCredentials()
      ) {
    return true;
  }

  return !Settings.DoNotStartAPfallback_ConnectFail();
}

} // namespace wifi
} // namespace net
} // namespace ESPEasy

#endif // if FEATURE_WIFI
