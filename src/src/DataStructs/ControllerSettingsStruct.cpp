#include "../DataStructs/ControllerSettingsStruct.h"

#include "../ESPEasyCore/ESPEasy_Log.h"
#include "../../ESPEasy/net/ESPEasyNetwork.h"
#include "../../ESPEasy/net/Globals/NWPlugins.h"
#include "../Helpers/Misc.h"
#include "../Helpers/Networking.h"
#include "../Helpers/StringConverter.h"


#include <IPAddress.h>
#include <WString.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>


void ControllerSettingsStruct::reset() {
  // Need to make sure every byte between the members is also zero
  // Otherwise the checksum will fail and settings will be saved too often.
  memset(this, 0, sizeof(ControllerSettingsStruct));

  UseDNS                                        = DEFAULT_SERVER_USEDNS;
  Port                                          = DEFAULT_PORT;
  MinimalTimeBetweenMessages                    = CONTROLLER_DELAY_QUEUE_DELAY_DFLT;
  MaxQueueDepth                                 = CONTROLLER_DELAY_QUEUE_DEPTH_DFLT;
  MaxRetry                                      = CONTROLLER_DELAY_QUEUE_RETRY_DFLT;
  DeleteOldest                                  = DEFAULT_CONTROLLER_DELETE_OLDEST;
  ClientTimeout                                 = CONTROLLER_CLIENTTIMEOUT_DFLT;
  MustCheckReply                                = DEFAULT_CONTROLLER_MUST_CHECK_REPLY;
  SampleSetInitiator                            = INVALID_TASK_INDEX;
  KeepAliveTime                                 = CONTROLLER_KEEP_ALIVE_TIME_DFLT;

  // All these bits are already set to 0 by the memset call
  /*
  VariousBits1.mqtt_cleanSession                = 0;
  VariousBits1.mqtt_not_sendLWT                 = 0;
  VariousBits1.mqtt_not_willRetain              = 0;
  VariousBits1.mqtt_uniqueMQTTclientIdReconnect = 0;
  VariousBits1.mqtt_retainFlag                  = 0;
  VariousBits1.useExtendedCredentials           = 0;
  VariousBits1.sendBinary                       = 0;
  VariousBits1.allowExpire                      = 0;
  VariousBits1.deduplicate                      = 0;
  VariousBits1.useLocalSystemTime               = 0;
  VariousBits1.TLStype                          = 0;
  VariousBits1.mqttAutoDiscovery                = 0;
  */

  safe_strncpy(ClientID, F(CONTROLLER_DEFAULT_CLIENTID), sizeof(ClientID));
}

bool ControllerSettingsStruct::isSet() const {
  if (UseDNS) {
    return HostName[0] != 0;
  }
  return ipSet();
}

void ControllerSettingsStruct::validate() {
  if (Port > 65535) { Port = 0; }

  if ((MinimalTimeBetweenMessages < 1) ||  (MinimalTimeBetweenMessages > CONTROLLER_DELAY_QUEUE_DELAY_MAX)) {
    MinimalTimeBetweenMessages = CONTROLLER_DELAY_QUEUE_DELAY_DFLT;
  }

  if (MaxQueueDepth > CONTROLLER_DELAY_QUEUE_DEPTH_MAX) { MaxQueueDepth = CONTROLLER_DELAY_QUEUE_DEPTH_DFLT; }

  if (MaxRetry > CONTROLLER_DELAY_QUEUE_RETRY_MAX) { MaxRetry = CONTROLLER_DELAY_QUEUE_RETRY_MAX; }

  if (MaxQueueDepth == 0) { MaxQueueDepth = CONTROLLER_DELAY_QUEUE_DEPTH_DFLT; }

  if (MaxRetry == 0) { MaxRetry = CONTROLLER_DELAY_QUEUE_RETRY_DFLT; }

  if ((ClientTimeout < 10) || (ClientTimeout > CONTROLLER_CLIENTTIMEOUT_MAX)) {
    ClientTimeout = CONTROLLER_CLIENTTIMEOUT_DFLT;
  }
  ZERO_TERMINATE(HostName);
  ZERO_TERMINATE(Publish);
  ZERO_TERMINATE(Subscribe);
  ZERO_TERMINATE(MQTTLwtTopic);
  ZERO_TERMINATE(LWTMessageConnect);
  ZERO_TERMINATE(LWTMessageDisconnect);
  ZERO_TERMINATE(ClientID);
  ZERO_TERMINATE(MqttAutoDiscoveryTopic);
  ZERO_TERMINATE(MqttAutoDiscoveryConfig);
  ZERO_TERMINATE(MqttAutoDiscoveryTrigger);


  #if FEATURE_MQTT
    #if FEATURE_MQTT_TLS
    if (TLStype() == TLS_types::NoTLS) {
      if (Port == 8883) {
        Port = 1883;
        addLog(LOG_LEVEL_ERROR, F("Not using TLS, but port set to secure 8883. Use port 1883 instead"));
      }
    } else {
      if (Port == 1883) {
        Port = 8883;
        addLog(LOG_LEVEL_ERROR, F("Using TLS, but port set to insecure port 1883. Use port 8883 instead"));
      }
    }
    #else
    if (Port == 8883) {
      // No TLS support, so when switching builds, make sure it can still work.
      Port = 1883;
      addLog(LOG_LEVEL_ERROR, F("Not using TLS, but port set to secure 8883. Use port 1883 instead"));
    }
    #endif
  #endif

}

String ControllerSettingsStruct::getHost() const {
  if (UseDNS) {
    return HostName;
  }
  return formatIP(getIP());
}

void ControllerSettingsStruct::setHostname(const String& controllerhostname) {
  safe_strncpy(HostName, controllerhostname.c_str(), sizeof(HostName));
  updateIPcache();
}

bool ControllerSettingsStruct::checkHostReachable(bool quick) {
  if (!isSet()) {
    // No IP/hostname set
    return false;
  }

  if (!NetworkConnected(10)) {
    return false; // Not connected, so no use in wasting time to connect to a host.
  }
  delay(0);       // Make sure the Watchdog will not trigger a reset.

  if (quick && ipSet()) { return true; }

  if (UseDNS) {
    if (!updateIPcache()) {
      return false;
    }
  }
  return hostReachable(getIP());
}

#if FEATURE_HTTP_CLIENT
bool ControllerSettingsStruct::connectToHost(WiFiClient& client) {
  if (!checkHostReachable(true)) {
    return false; // Host not reachable
  }
  uint8_t retry     = 2;
  bool    connected = false;

  while (retry > 0 && !connected) {
    --retry;
    connected = connectClient(client, getIP(), Port, ClientTimeout);

    if (connected) { return true; }

    if (!checkHostReachable(false)) {
      return false;
    }
  }
  return false;
}

#endif // FEATURE_HTTP_CLIENT

bool ControllerSettingsStruct::beginPacket(WiFiUDP& client) {
  if (!checkHostReachable(true)) {
    return false; // Host not reachable
  }
  uint8_t retry = 2;

  while (retry > 0) {
    --retry;
    FeedSW_watchdog();

    if (client.beginPacket(getIP(), Port) == 1) {
      return true;
    }

    if (!checkHostReachable(false)) {
      return false;
    }
    delay(10);
  }
  return false;
}

String ControllerSettingsStruct::getHostPortString() const {
  String result = getHost();

  result += ':';
  result += Port;
  return result;
}

bool ControllerSettingsStruct::ipSet() const {
  for (uint8_t i = 0; i < 4; ++i) {
    if (IP[i] != 0) { return true; }
  }
  return false;
}

bool ControllerSettingsStruct::updateIPcache() {
  if (!UseDNS) {
    return true;
  }

  if (!ESPEasy::net::NetworkConnected()) { return false; }
  IPAddress tmpIP;

  if (resolveHostByName(HostName, tmpIP, ClientTimeout)) {
    for (uint8_t x = 0; x < 4; x++) {
      IP[x] = tmpIP[x];
    }
    return true;
  }
  return false;
}

/*
bool ControllerSettingsStruct::mqtt_cleanSession() const
{
   return bitRead(VariousFlags, 1);
   }

   void ControllerSettingsStruct::mqtt_cleanSession(bool value)
   {
   bitWrite(VariousFlags, 1, value);
   }

   bool ControllerSettingsStruct::mqtt_sendLWT() const
   {
   return !bitRead(VariousFlags, 2);
   }

   void ControllerSettingsStruct::mqtt_sendLWT(bool value)
   {
   bitWrite(VariousFlags, 2, !value);
   }

   bool ControllerSettingsStruct::mqtt_willRetain() const
   {
   return !bitRead(VariousFlags, 3);
   }

   void ControllerSettingsStruct::mqtt_willRetain(bool value)
   {
   bitWrite(VariousFlags, 3, !value);
   }

   bool ControllerSettingsStruct::mqtt_uniqueMQTTclientIdReconnect() const
   {
   return bitRead(VariousFlags, 4);
   }

   void ControllerSettingsStruct::mqtt_uniqueMQTTclientIdReconnect(bool value)
   {
   bitWrite(VariousFlags, 4, value);
   }

   bool ControllerSettingsStruct::mqtt_retainFlag() const
   {
   return bitRead(VariousFlags, 5);
   }

   void ControllerSettingsStruct::mqtt_retainFlag(bool value)
   {
   bitWrite(VariousFlags, 5, value);
   }

   bool ControllerSettingsStruct::useExtendedCredentials() const
   {
   return bitRead(VariousFlags, 6);
   }

   void ControllerSettingsStruct::useExtendedCredentials(bool value)
   {
   bitWrite(VariousFlags, 6, value);
   }

   bool ControllerSettingsStruct::sendBinary() const
   {
   return bitRead(VariousFlags, 7);
   }

   void ControllerSettingsStruct::sendBinary(bool value)
   {
   bitWrite(VariousFlags, 7, value);
   }

   bool ControllerSettingsStruct::allowExpire() const
   {
   return bitRead(VariousFlags, 9);
   }

   void ControllerSettingsStruct::allowExpire(bool value)
   {
   bitWrite(VariousFlags, 9, value);
   }

   bool ControllerSettingsStruct::deduplicate() const
   {
   return bitRead(VariousFlags, 10);
   }

   void ControllerSettingsStruct::deduplicate(bool value)
   {
   bitWrite(VariousFlags, 10, value);
   }

   bool ControllerSettingsStruct::useLocalSystemTime() const
   {
   return bitRead(VariousFlags, 11);
   }

   void ControllerSettingsStruct::useLocalSystemTime(bool value)
   {
  bitWrite(VariousFlags, 11, value);
}
*/

#if FEATURE_MQTT_TLS || FEATURE_HTTP_TLS
String ControllerSettingsStruct::getCertificateFilename() const
{
  return getCertificateFilename(TLStype());
}

String ControllerSettingsStruct::getCertificateFilename(TLS_types tls_type) const
{
  String certFile = HostName;
  if (certFile.isEmpty()) {
    certFile = F("<HostName>");
  }

  switch (tls_type) {
    case TLS_types::NoTLS:
    case TLS_types::TLS_insecure:
      return EMPTY_STRING;
/*
    case TLS_types::TLS_PSK:
      certFile += F(".psk");
      break;
*/
/*
    case TLS_types::TLS_CA_CLI_CERT:
      certFile += F(".caclicert");
      break;
*/
    case TLS_types::TLS_CA_CERT:
      certFile += F(".cacert");
      break;
    case TLS_types::TLS_FINGERPRINT:
      certFile += F(".fp");
      break;
  }

  // Only use the last 29 bytes of the filename
  if (certFile.length() > 28) {
    certFile = certFile.substring(certFile.length() - 28);
  }
  
  return certFile;
}
#endif // #if FEATURE_MQTT_TLS || FEATURE_HTTP_TLS


uint32_t ControllerSettingsStruct::getSuggestedTimeout(int index) const
{
  if (MustCheckReply) {
    auto data = ESPEasy::net::getDefaultRoute_NWPluginData_static_runtime();
    if (data) {
      return data->getSuggestedTimeout(index, ClientTimeout);
    }
  }
  return ClientTimeout;
}

UP_ControllerSettingsStruct doMakeControllerSettings()
{
  // Need to make sure every byte between the members is also zero
  // Otherwise the checksum will fail and settings will be saved too often.
  // Therefore we're using calloc instead of malloc.
#if defined(USE_SECOND_HEAP) || defined(ESP32)
  void * calloc_ptr = special_calloc(1,sizeof(ControllerSettingsStruct)); 
  UP_ControllerSettingsStruct T(calloc_ptr ? new (calloc_ptr)  ControllerSettingsStruct() : nullptr);
#else
  UP_ControllerSettingsStruct T(new (std::nothrow)  ControllerSettingsStruct());
#endif
  if (T) T->reset();
  return T;
}