#include "../Helpers/OTA.h"

#include "../ESPEasyCore/ESPEasy_Log.h"
#include "../ESPEasyCore/Serial.h"
#include "../Globals/SecuritySettings.h"
#include "../Globals/Services.h"
#include "../Globals/Settings.h"
#include "../Helpers/FS_Helper.h"
#include "../Helpers/Hardware_device_info.h"
#include "../Helpers/Misc.h"
#include "../Helpers/StringConverter.h"
#include "../WebServer/AccessControl.h"

#if FEATURE_ARDUINO_OTA
  //enable Arduino OTA updating.
  //Note: This adds around 10kb to the firmware size, and 1kb extra ram.
  #include <ArduinoOTA.h>
#endif


#ifndef ARDUINO_OTA_PORT
  #if defined(ESP32)
    #define ARDUINO_OTA_PORT  3232
  #else
    // Do not use port 8266 for OTA, since that's used for ESPeasy p2p
    #define ARDUINO_OTA_PORT  18266
  #endif
#endif

# ifndef NO_HTTP_UPDATER

bool OTA_possible(uint32_t& maxSketchSize, bool& use2step) {
#if defined(ESP8266)

  #define SMALLEST_OTA_IMAGE 276848 // smallest known 2-step OTA image
  #define MAX_SKETCH_SIZE 1044464   // 1020 kB - 16 bytes


  // Compute the current free space and sketch size, rounded to 4k blocks.
  // These block bounaries are needed for erasing a full block on flash.
  const uint32_t freeSketchSpace            = (getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
  const uint32_t currentSketchSize          = (getSketchSize() + 0x1000) & 0xFFFFF000;
  const uint32_t smallestOtaImageSizeNeeded = (((SMALLEST_OTA_IMAGE + 16) + 0x1000) & 0xFFFFF000);
  const bool     otaPossible                = freeSketchSpace >= smallestOtaImageSizeNeeded;
  use2step = freeSketchSpace < currentSketchSize; // Assume the new image has the same size.

  if (use2step) {
    const uint32_t totalSketchSpace = freeSketchSpace + currentSketchSize;
    maxSketchSize = totalSketchSpace - smallestOtaImageSizeNeeded;
  } else {
    maxSketchSize = freeSketchSpace;
  }
  maxSketchSize -= 16; // Must leave 16 bytes at the end.

  if (maxSketchSize > MAX_SKETCH_SIZE) { maxSketchSize = MAX_SKETCH_SIZE; }
  return otaPossible;
#elif defined(ESP32)
  // ESP32 writes an OTA image to the "other" app partition.
  // Thus what is reported as "free" sketch space is the size of the not used app partition.
  maxSketchSize = getFreeSketchSpace();
  use2step      = false;
  return true;
#else // if defined(ESP8266)
  return false;
#endif // if defined(ESP8266)
}

// The handlers for /update are part of the HTTP updater libraries, which don't check the IP address of the client.
// This handler must be added before those, so it can take over any request for /update (including file uploads)
// from a client that isn't allowed. The uploaded data is ignored, as canUpload() returns false by default.
# ifdef ESP32
class OTA_IPfilter : public RequestHandler {
public:

  using RequestHandler::canHandle;

  bool canHandle(WebServer& server, HTTPMethod method, const String& uri) override {
    return isBlocked(uri);
  }

  bool handle(WebServer& server, HTTPMethod method, const String& uri) override {
    clientIPallowed(); // Sends the 403 response
    return true;
  }

# endif // ifdef ESP32
# ifdef ESP8266
#  ifdef CORE_POST_3_0_0
using OTA_uri_t = const String&;
#  else // ifdef CORE_POST_3_0_0
using OTA_uri_t = String;
#  endif // ifdef CORE_POST_3_0_0

class OTA_IPfilter : public ESP8266WebServer::RequestHandlerType {
public:

  bool canHandle(HTTPMethod method, OTA_uri_t uri) override {
    return isBlocked(uri);
  }

  bool handle(ESP8266WebServer& server, HTTPMethod method, OTA_uri_t uri) override {
    clientIPallowed(); // Sends the 403 response
    return true;
  }

# endif // ifdef ESP8266

private:

  static bool isBlocked(const String& uri) {
    return equals(uri, F("/update")) && !clientIPallowed(false);
  }
};

static OTA_IPfilter ota_IPfilter;

void OTA_updateCredentials()
{
  uint32_t maxSketchSize{};
  bool     use2step{};
  // allow OTA to smaller version of ESPEasy/other firmware
  static bool setupDone = false;
  if (Settings.AllowOTAUnlimited() || OTA_possible(maxSketchSize, use2step)) {
    if (!setupDone) {
      web_server.addHandler(&ota_IPfilter); // Must be added before the handlers of httpUpdater
      httpUpdater.setup(
        &web_server,
        DEFAULT_ADMIN_USERNAME,
        SecuritySettings.getPassword());
      setupDone = true;
    }
  }
  if (setupDone) {
    // Old password can stay valid: 
    // this can happen if "Allow OTA without size-check" is 
    // switched off on a unit that is too small for a normal OTA
    httpUpdater.updateCredentials(
      DEFAULT_ADMIN_USERNAME,
      SecuritySettings.getPassword());
  }
}


#endif

#if FEATURE_ARDUINO_OTA

/********************************************************************************************\
   Allow updating via the Arduino OTA-protocol. (this allows you to upload directly from platformio)
 \*********************************************************************************************/
void ArduinoOTAInit()
{
  if (Settings.ArduinoOTAEnable) {
    # ifndef BUILD_NO_RAM_TRACKER
    checkRAM(F("ArduinoOTAInit"));
    # endif // ifndef BUILD_NO_RAM_TRACKER

    ArduinoOTA.setPort(ARDUINO_OTA_PORT);
    ArduinoOTA.setHostname(Settings.getHostname().c_str());

    if (SecuritySettings.hasAdminPassword()) {
      ArduinoOTA.setPassword(SecuritySettings.Password);
    }

    ArduinoOTA.onStart([]() {
      serialPrintln(F("OTA  : Start upload"));
      ArduinoOTAtriggered = true;
      ESPEASY_FS.end(); // important, otherwise it fails
    });

    ArduinoOTA.onEnd([]() {
      serialPrintln(F("\nOTA  : End"));

      // "dangerous": if you reset during flash you have to reflash via serial
      // so dont touch device until restart is complete
      serialPrintln(F("\nOTA  : DO NOT RESET OR POWER OFF UNTIL BOOT+FLASH IS COMPLETE."));

      // delay(100);
      // reboot(); //Not needed, node reboots automaticall after calling onEnd and succesfully flashing
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
      if (Settings.UseSerial) {
        serialPrintln(concat(F("OTA  : Progress "), (progress / (total / 100))));
      }
    });

    ArduinoOTA.onError([](ota_error_t error) {
      serialPrint(F("\nOTA  : Error (will reboot): "));

      if (error == OTA_AUTH_ERROR) { serialPrintln(F("Auth Failed")); }
      else if (error == OTA_BEGIN_ERROR) { serialPrintln(F("Begin Failed")); }
      else if (error == OTA_CONNECT_ERROR) { serialPrintln(F("Connect Failed")); }
      else if (error == OTA_RECEIVE_ERROR) { serialPrintln(F("Receive Failed")); }
      else if (error == OTA_END_ERROR) { serialPrintln(F("End Failed")); }

      delay(100);
      reboot(IntendedRebootReason_e::OTA_error);
    });

    #if defined(ESP8266) && FEATURE_MDNS
    ArduinoOTA.begin(true);
    #else
    ArduinoOTA.begin();
    #endif

    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(LOG_LEVEL_INFO, concat(F("OTA  : Arduino OTA enabled on port "), ARDUINO_OTA_PORT));
    }
  }
}

void ArduinoOTA_handle()
{
  ArduinoOTA.handle();
}

#endif // if FEATURE_ARDUINO_OTA
