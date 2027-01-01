#include "../WebServer/WiFiScanner.h"

#include "../WebServer/AccessControl.h"
#include "../WebServer/ESPEasy_WebServer.h"
#include "../WebServer/HTML_wrappers.h"
#include "../Helpers/StringConverter.h"
#include "../../ESPEasy/net/wifi/ESPEasyWifi.h"
#include "../../ESPEasy/net/Globals/WiFi_AP_Candidates.h"

#ifdef USES_ESPEASY_NOW
#include "../Globals/ESPEasy_now_handler.h"
#endif

#ifdef WEBSERVER_NEW_UI

// ********************************************************************************
// Web Interface Wifi scanner
// ********************************************************************************
void handle_wifiscanner_json() {
  #ifndef BUILD_NO_RAM_TRACKER
  checkRAM(F("handle_wifiscanner"));
  #endif

  if (!isLoggedIn()) { return; }
  navMenuIndex = MENU_INDEX_TOOLS;
  TXBuffer.startJsonStream();
  addHtml('[', '{');
  bool firstentry = true;

  if (ESPEasy::net::wifi::WiFi_AP_Candidates.scanComplete() <= 0) {
    WiFiMode_t cur_wifimode = WiFi.getMode();
    ESPEasy::net::wifi::WifiScan(false);
    ESPEasy::net::wifi::setWifiMode(cur_wifimode);
  }

  for (auto it = ESPEasy::net::wifi::WiFi_AP_Candidates.scanned_begin(); it != ESPEasy::net::wifi::WiFi_AP_Candidates.scanned_end(); ++it)
  {
    if (firstentry) { firstentry = false; }
    else { addHtml(',', '{'); }
    const String authType = it->encryption_type();
    if (authType.length() > 0) {
      stream_next_json_object_value(F("auth"), authType);
    }
    stream_next_json_object_value(getLabel(LabelType::SSID),      it->ssid);
    stream_next_json_object_value(getLabel(LabelType::BSSID),     it->bssid.toString());
    stream_next_json_object_value(getLabel(LabelType::CHANNEL),   it->channel);
    stream_last_json_object_value(getLabel(LabelType::WIFI_RSSI), it->rssi);
  }
  if (firstentry) {
    addHtml('}');
  }
  addHtml(']');
  TXBuffer.endStream();
}

#endif // WEBSERVER_NEW_UI

#ifdef WEBSERVER_WIFI_SCANNER

void handle_wifiscanner() {
  #ifndef BUILD_NO_RAM_TRACKER
  checkRAM(F("handle_wifiscanner"));
  #endif

  // Check for logged in state before potentially interrupting WiFi connection
  if (!isLoggedIn()) { return; }

  WiFiMode_t cur_wifimode = WiFi.getMode();
  ESPEasy::net::wifi::WifiScan(false);
  ESPEasy::net::wifi::WiFi_AP_Candidates.process_WiFiscan();
  int16_t scanCompleteStatus = ESPEasy::net::wifi::WiFi_AP_Candidates.scanComplete();
  ESPEasy::net::wifi::setWifiMode(cur_wifimode);

  if (!startStream_send_stdTemplate(MENU_INDEX_TOOLS)) { return; }

  html_table_class_multirow();
  html_TR();
  html_table_header(getLabel(LabelType::SSID));
  html_table_header(getLabel(LabelType::BSSID));
  html_table_header(F("Network info"));
  html_table_header(F("RSSI"), 50);

  if (scanCompleteStatus <= 0) {
    addHtml(F("No Access Points found"));
  }
  else
  {
    for (auto it = ESPEasy::net::wifi::WiFi_AP_Candidates.scanned_begin(); it != ESPEasy::net::wifi::WiFi_AP_Candidates.scanned_end(); ++it)
    {
      html_TR_TD();
      addHtml(it->toString(F("<TD>")));
      html_TD();
      getWiFi_RSSI_icon(it->rssi, 45);
      #ifdef USES_ESPEASY_NOW
        ESPEasy_now_handler.addPeerFromWiFiScan(*it);
      #endif
    }
  }

  html_end_table();
  sendTail_stdtemplate();
}

#endif // ifdef WEBSERVER_WIFI_SCANNER