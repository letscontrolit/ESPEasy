#ifndef CUSTOMBUILD_DEFINE_PLUGIN_SETS_H
#define CUSTOMBUILD_DEFINE_PLUGIN_SETS_H

#include "../../include/ESPEasy_config.h"

#ifdef ESP32
#include <esp_idf_version.h>
#endif


#if defined(PLUGIN_BUILD_MAX32_ESP32) && !defined(PLUGIN_BUILD_MAX_ESP32)
  #define PLUGIN_BUILD_MAX_ESP32
#endif


/*
#################################################
 This is the place where plugins are registered
#################################################
To create/register a plugin, you have to :
- find an available number, ie 777.
- Create your own plugin, ie as "_P777_myfunction.ino"
- be sure it starts with ""#ifdef USES_P777", and ends with "#endif"
- then register it into the PLUGIN_SET_EXPERIMENTAL block (see below)
 #ifdef PLUGIN_SET_EXPERIMENTAL
     #define USES_P777   // MYsuperPlugin
 #endif
 - you can from now on test it by compiling using the PLUGIN_BUILD_DEV flag
 either by adding "-DPLUGIN_BUILD_DEV" when compiling, or by momentarly
 adding "#define PLUGIN_BUILD_DEV" at the top of the ESPEasy.ino file
 - You will then have to push a PR including your plugin + the corret line (#define USES_P777) added to this file
 When found stable enough, the maintainer (and only him) will choose to move it to COLLECTION or NORMAL
*/

//#define FEATURE_SD 1

/******************************************************************************\
 * WebServer pages   **********************************************************
\******************************************************************************/
// FIXME TD-er: Make useful selections for these pages to be included. (e.g. view only)


// FIXME TD-er: Disable Arduino OTA for now, seems to cause crashes/bootloop on some ESP32-variants (C3/C6, maybe more)
// No idea why, disabled on 2026/09/22
#ifdef FEATURE_ARDUINO_OTA
  #undef FEATURE_ARDUINO_OTA
#endif
#define FEATURE_ARDUINO_OTA 0



#ifndef WEBSERVER_CUSTOM_BUILD_DEFINED
    #ifndef WEBSERVER_TIMINGSTATS
        #define WEBSERVER_TIMINGSTATS
    #endif
    #ifndef WEBSERVER_SYSVARS
        #define WEBSERVER_SYSVARS
    #endif
    #ifndef WEBSERVER_NEW_UI
    //    #define WEBSERVER_NEW_UI
    #endif
    #ifndef WEBSERVER_I2C_SCANNER
        #define WEBSERVER_I2C_SCANNER
    #endif
    #ifndef WEBSERVER_CSVVAL
      #define WEBSERVER_CSVVAL
    #endif
    #ifndef WEBSERVER_FAVICON
        #define WEBSERVER_FAVICON
    #endif
    #ifndef WEBSERVER_CSS
        #define WEBSERVER_CSS
    #endif
    #ifndef WEBSERVER_INCLUDE_JS
        #define WEBSERVER_INCLUDE_JS
    #endif
    #ifndef WEBSERVER_LOG
    #ifndef PLUGIN_BUILD_MINIMAL_OTA
        #define WEBSERVER_LOG
    #endif
    #endif
    #ifndef WEBSERVER_JSON
        #define WEBSERVER_JSON
    #endif
    #ifndef WEBSERVER_GITHUB_COPY
        #if !(defined(LIMIT_BUILD_SIZE) || defined(ESP8266))
          #define WEBSERVER_GITHUB_COPY
        #endif
    #endif
    #ifndef WEBSERVER_ROOT
        #define WEBSERVER_ROOT
    #endif
    #ifndef WEBSERVER_ADVANCED
        #define WEBSERVER_ADVANCED
    #endif
    #ifndef WEBSERVER_CONFIG
        #define WEBSERVER_CONFIG
    #endif
    #ifndef WEBSERVER_NETWORK
//        #ifdef ESP32
            #define WEBSERVER_NETWORK
//        #endif
    #endif
    #ifndef WEBSERVER_CONTROL
        #define WEBSERVER_CONTROL
    #endif
    #ifndef WEBSERVER_CONTROLLERS
        #define WEBSERVER_CONTROLLERS
    #endif
    #ifndef WEBSERVER_CUSTOM
        #define WEBSERVER_CUSTOM
    #endif
    #ifndef WEBSERVER_DEVICES
        #define WEBSERVER_DEVICES
    #endif
    #ifndef WEBSERVER_DOWNLOAD
        #define WEBSERVER_DOWNLOAD
    #endif
    #ifndef WEBSERVER_FACTORY_RESET
        #define WEBSERVER_FACTORY_RESET
    #endif
    #ifndef WEBSERVER_FILELIST
        #define WEBSERVER_FILELIST
    #endif
    #ifndef WEBSERVER_HARDWARE
        #define WEBSERVER_HARDWARE
    #endif
    #ifndef WEBSERVER_INTERFACES
        #define WEBSERVER_INTERFACES
    #endif
    #ifndef WEBSERVER_PINSTATES
        #define WEBSERVER_PINSTATES
    #endif
    #ifndef WEBSERVER_RULES
        #define WEBSERVER_RULES
    #endif
    #ifndef WEBSERVER_SETUP
        #define WEBSERVER_SETUP
    #endif
    #ifndef WEBSERVER_SYSINFO
        #define WEBSERVER_SYSINFO
    #endif
    #ifndef WEBSERVER_METRICS
        #define WEBSERVER_METRICS
    #endif
    #ifndef WEBSERVER_TOOLS
        #define WEBSERVER_TOOLS
    #endif
    #ifndef WEBSERVER_UPLOAD
        #define WEBSERVER_UPLOAD
    #endif
    #ifndef WEBSERVER_WIFI_SCANNER
        #define WEBSERVER_WIFI_SCANNER
    #endif
    #ifndef WEBSERVER_NEW_RULES
//        #define WEBSERVER_NEW_RULES
    #endif
#endif

#ifdef WEBSERVER_CSS
  #ifndef WEBSERVER_EMBED_CUSTOM_CSS
    #ifndef EMBED_ESPEASY_DEFAULT_MIN_CSS
      #define EMBED_ESPEASY_DEFAULT_MIN_CSS
    #endif
    #ifndef EMBED_ESPEASY_DEFAULT_MIN_CSS_USE_GZ // Use gzipped minified css (saves ~3.7 kB of .bin size)
      #define EMBED_ESPEASY_DEFAULT_MIN_CSS_USE_GZ
    #endif
  #endif
#endif


#ifndef PLUGIN_BUILD_CUSTOM
    #ifndef FEATURE_SSDP
        #define FEATURE_SSDP  0
    #endif
    #ifndef FEATURE_TIMING_STATS
        #define FEATURE_TIMING_STATS  1
    #endif
    #ifndef FEATURE_I2CMULTIPLEXER
        #define FEATURE_I2CMULTIPLEXER  1
    #endif
    #ifndef FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES
        #define FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 1
    #endif
    #ifndef FEATURE_EXT_RTC
        #define FEATURE_EXT_RTC 1
    #endif
#endif

#if defined(PLUGIN_DISPLAY_A_COLLECTION) || defined(PLUGIN_DISPLAY_B_COLLECTION)
  // Display builds are getting too large, so for now disable ETH for display builds
  // Update: By splitting Display into A and B, there is enough space available to enable ETH for now
  // #if FEATURE_ETHERNET
  //   #undef FEATURE_ETHERNET
  // #endif
  #ifndef BUILD_NO_DEBUG
    #define BUILD_NO_DEBUG
  #endif
#endif


#ifdef MEMORY_ANALYSIS
  #ifdef MQTT_ONLY
    #define USES_C002   // Domoticz MQTT
    #define USES_C005   // Home Assistant (openHAB) MQTT
    #define USES_C006   // PiDome MQTT
    #define USES_C014   // homie 3 & 4dev MQTT
    #define USES_P037   // MQTTImport
  #endif
#endif

#ifndef FEATURE_TOOLTIPS
  #define FEATURE_TOOLTIPS  1
#endif // ifndef FEATURE_TOOLTIPS

/******************************************************************************\
 * Available options **********************************************************
\******************************************************************************/
#if defined(CORE_POST_2_5_0) && !defined(MEMORY_ANALYSIS) && !defined(USE_CUSTOM_H)
    #ifndef FEATURE_SETTINGS_ARCHIVE
    // FIXME TD-er: Disabled for now, to reduce binary size
//        #define FEATURE_SETTINGS_ARCHIVE 1
    #endif // ifndef FEATURE_SETTINGS_ARCHIVE
#endif

#if defined(FEATURE_SETTINGS_ARCHIVE) && defined(FORCE_PRE_2_5_0)
  #undef FEATURE_SETTINGS_ARCHIVE
#endif

#ifndef FEATURE_NO_HTTP_CLIENT
  #define FEATURE_NO_HTTP_CLIENT  0
#endif


/******************************************************************************\
 * BUILD Configs **************************************************************
\******************************************************************************/

// IR library is large, so make a separate build including stable plugins and IR.
#ifdef PLUGIN_BUILD_DEV_IR
    #define PLUGIN_BUILD_DEV       // add dev
    #define PLUGIN_BUILD_IR
#endif

#ifdef PLUGIN_BUILD_COLLECTION_IR
    #define PLUGIN_BUILD_COLLECTION   // add collection
    #define PLUGIN_BUILD_IR
#endif

#ifdef PLUGIN_BUILD_MINIMAL_IR
    #ifndef FEATURE_DOMOTICZ
        #define FEATURE_DOMOTICZ  1
    #endif
    #ifndef FEATURE_FHEM
        #define FEATURE_FHEM  1
    #endif
    #ifndef FEATURE_HOMEASSISTANT_OPENHAB
        #define FEATURE_HOMEASSISTANT_OPENHAB 1
    #endif

    #define PLUGIN_BUILD_MINIMAL_OTA
    #define PLUGIN_DESCR  "Minimal, IR"
    #define PLUGIN_BUILD_IR
#endif

#ifdef PLUGIN_BUILD_MINIMAL_IRext
    #ifndef FEATURE_DOMOTICZ
        #define FEATURE_DOMOTICZ  1
    #endif
    #ifndef FEATURE_FHEM
        #define FEATURE_FHEM  1
    #endif
    #ifndef FEATURE_HOMEASSISTANT_OPENHAB
        #define FEATURE_HOMEASSISTANT_OPENHAB 1
    #endif

    #define PLUGIN_BUILD_MINIMAL_OTA
    #define PLUGIN_DESCR  "Minimal, IR with AC"
    #define PLUGIN_BUILD_IR_EXTENDED
#endif

#ifdef PLUGIN_BUILD_NORMAL_IR
    #define PLUGIN_BUILD_NORMAL     // add stable
    #define PLUGIN_DESCR  "Normal, IR"
    #define PLUGIN_BUILD_IR
#endif

#ifdef PLUGIN_BUILD_NORMAL_IRext
  #define PLUGIN_BUILD_NORMAL     // add stable
  #if defined(PLUGIN_SET_COLLECTION_ESP32)
    #define PLUGIN_DESCR  "Collection_A, IR with AC"
  #elif defined(PLUGIN_SET_COLLECTION_B_ESP32)
    #define PLUGIN_DESCR  "Collection_B, IR with AC"
  #elif defined(PLUGIN_SET_COLLECTION_C_ESP32)
    #define PLUGIN_DESCR  "Collection_C, IR with AC"
  #elif defined(PLUGIN_SET_COLLECTION_D_ESP32)
    #define PLUGIN_DESCR  "Collection_D, IR with AC"
  #elif defined(PLUGIN_SET_COLLECTION_E_ESP32)
    #define PLUGIN_DESCR  "Collection_E, IR with AC"
  #elif defined(PLUGIN_SET_COLLECTION_F_ESP32)
    #define PLUGIN_DESCR  "Collection_F, IR with AC"
  #elif defined(PLUGIN_SET_COLLECTION_G_ESP32)
    #define PLUGIN_DESCR  "Collection_G, IR with AC"
  #elif defined(PLUGIN_SET_COLLECTION_H_ESP32)
    #define PLUGIN_DESCR  "Collection_H, IR with AC"
  #else
    #define PLUGIN_DESCR  "Normal, IR with AC"
  #endif
  #define PLUGIN_BUILD_IR_EXTENDED
#endif

#ifdef PLUGIN_BUILD_DEV
  #define  PLUGIN_SET_EXPERIMENTAL
  #define  CONTROLLER_SET_EXPERIMENTAL
  #define  NOTIFIER_SET_EXPERIMENTAL
  #define  PLUGIN_BUILD_COLLECTION   // add collection
#endif

#ifdef PLUGIN_BUILD_COLLECTION_A
  #define PLUGIN_DESCR  "Collection_A"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_A
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifdef PLUGIN_BUILD_COLLECTION_B
  #define PLUGIN_DESCR  "Collection_B"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_B
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifdef PLUGIN_BUILD_COLLECTION_C
  #define PLUGIN_DESCR  "Collection_C"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_C
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifdef PLUGIN_BUILD_COLLECTION_D
  #define PLUGIN_DESCR  "Collection_D"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_D
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifdef PLUGIN_BUILD_COLLECTION_E
  #define PLUGIN_DESCR  "Collection_E"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_E
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifdef PLUGIN_BUILD_COLLECTION_F
  #define PLUGIN_DESCR  "Collection_F"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_F
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifdef PLUGIN_BUILD_COLLECTION_G
  #define PLUGIN_DESCR  "Collection_G"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_G
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifdef PLUGIN_BUILD_COLLECTION_H
  #define PLUGIN_DESCR  "Collection_H"
  #define PLUGIN_SET_COLLECTION
  #define PLUGIN_SET_COLLECTION_H
  #define CONTROLLER_SET_COLLECTION
  #define NOTIFIER_SET_COLLECTION
  #define PLUGIN_BUILD_NORMAL     // add stable
#endif

#ifndef PLUGIN_BUILD_CUSTOM
  #ifndef PLUGIN_BUILD_NORMAL
    #define PLUGIN_BUILD_NORMAL // defaults to stable, if not custom
  #endif
#endif

#ifdef PLUGIN_CLIMATE_A_COLLECTION
  #ifdef PLUGIN_BUILD_NORMAL
    #undef PLUGIN_BUILD_NORMAL
  #endif
  #define PLUGIN_SET_NONE // Specifically configured below
  #define CONTROLLER_SET_STABLE
  #define NOTIFIER_SET_STABLE
  #ifndef FEATURE_ESPEASY_P2P
    #define FEATURE_ESPEASY_P2P 1
  #endif
  #if defined(ESP8266) && !defined(LIMIT_BUILD_SIZE)
    #define LIMIT_BUILD_SIZE
  #endif

  #ifndef FEATURE_I2CMULTIPLEXER
    #define FEATURE_I2CMULTIPLEXER  1
  #endif
  #ifndef FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES
    #define FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 1
  #endif
  #define KEEP_TRIGONOMETRIC_FUNCTIONS_RULES
  #ifndef FEATURE_PLUGIN_STATS
    #define FEATURE_PLUGIN_STATS  1
  #endif
  #ifndef FEATURE_CHART_JS
    #define FEATURE_CHART_JS  1
  #endif
  #ifndef FEATURE_RULES_EASY_COLOR_CODE
    #define FEATURE_RULES_EASY_COLOR_CODE 1
  #endif
#endif // ifdef PLUGIN_CLIMATE_A_COLLECTION

#ifdef PLUGIN_CLIMATE_B_COLLECTION
  #ifdef PLUGIN_BUILD_NORMAL
    #undef PLUGIN_BUILD_NORMAL
  #endif
  #define PLUGIN_SET_NONE // Specifically configured below
  #define CONTROLLER_SET_STABLE
  #define NOTIFIER_SET_STABLE
  #ifndef FEATURE_ESPEASY_P2P
    #define FEATURE_ESPEASY_P2P 1
  #endif
  #if defined(ESP8266) && !defined(LIMIT_BUILD_SIZE)
    #define LIMIT_BUILD_SIZE
  #endif

  #ifndef FEATURE_I2CMULTIPLEXER
    #define FEATURE_I2CMULTIPLEXER  1
  #endif
  #ifndef FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES
    #define FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 1
  #endif
  #define KEEP_TRIGONOMETRIC_FUNCTIONS_RULES
  #ifndef FEATURE_PLUGIN_STATS
    #define FEATURE_PLUGIN_STATS  1
  #endif
  #ifndef FEATURE_CHART_JS
    #define FEATURE_CHART_JS  1
  #endif
  #ifndef FEATURE_RULES_EASY_COLOR_CODE
    #define FEATURE_RULES_EASY_COLOR_CODE 1
  #endif
#endif // ifdef PLUGIN_CLIMATE_B_COLLECTION

#ifdef PLUGIN_BUILD_NORMAL
    #define  PLUGIN_SET_STABLE
    #define  CONTROLLER_SET_STABLE
    #define  NOTIFIER_SET_STABLE
    #ifndef FEATURE_ESPEASY_P2P
      #define FEATURE_ESPEASY_P2P 1
    #endif

    #ifndef FEATURE_I2CMULTIPLEXER
        #define FEATURE_I2CMULTIPLEXER  1
    #endif
    #ifndef FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES
        #define FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 1
    #endif
    #define KEEP_TRIGONOMETRIC_FUNCTIONS_RULES
    #ifndef FEATURE_PLUGIN_STATS
        #define FEATURE_PLUGIN_STATS  1
    #endif
    #ifndef FEATURE_CHART_JS
    #ifdef ESP8266
        #define FEATURE_CHART_JS  0
    #endif
    #ifdef ESP32
        #define FEATURE_CHART_JS  1
    #endif
    #endif
    #ifndef FEATURE_RULES_EASY_COLOR_CODE
        #define FEATURE_RULES_EASY_COLOR_CODE 1
    #endif
#endif

#if FEATURE_FHEM
    #define USES_C009   // FHEM HTTP
#endif

#if FEATURE_HOMEASSISTANT_OPENHAB
    #define USES_C005   // Home Assistant (openHAB) MQTT
#endif

#ifdef PLUGIN_BUILD_MINIMAL_OTA
    // Disable ESPEasy p2p for minimal OTA builds.
    #ifdef FEATURE_ESPEASY_P2P
      #undef FEATURE_ESPEASY_P2P
    #endif
    #define FEATURE_ESPEASY_P2P 0

    #ifdef FEATURE_MDNS
      #undef FEATURE_MDNS
    #endif
    #define FEATURE_MDNS 0

    #ifdef FEATURE_SSDP
      #undef FEATURE_SSDP
    #endif
    #define FEATURE_SSDP 0

    #ifndef DISABLE_SC16IS752_Serial
      #define DISABLE_SC16IS752_Serial
    #endif

    #ifdef FEATURE_ARDUINO_OTA
      #undef FEATURE_ARDUINO_OTA
    #endif
    #define FEATURE_ARDUINO_OTA 0

    #ifndef PLUGIN_DESCR
      #define PLUGIN_DESCR  "Minimal 1M OTA"
    #endif


    #ifndef CONTROLLER_SET_NONE
      #define CONTROLLER_SET_NONE
    #endif

    #ifndef LIMIT_BUILD_SIZE
      #define LIMIT_BUILD_SIZE
    #endif

    #define BUILD_MINIMAL_OTA
    #ifndef BUILD_NO_DEBUG
      #define BUILD_NO_DEBUG
    #endif

//    #define USES_C001   // Domoticz HTTP
//    #define USES_C002   // Domoticz MQTT
//    #define USES_C005   // Home Assistant (openHAB) MQTT
//    #define USES_C006   // PiDome MQTT
  #if !FEATURE_NO_HTTP_CLIENT
    #define USES_C008   // Generic HTTP
  #endif
//    #define USES_C009   // FHEM HTTP
//    #define USES_C010   // Generic UDP
//    #define USES_C013   // ESPEasy P2P network

//    #define NOTIFIER_SET_STABLE
    #ifndef NOTIFIER_SET_NONE
      #define NOTIFIER_SET_NONE
    #endif

    #ifdef FEATURE_POST_TO_HTTP
      #undef FEATURE_POST_TO_HTTP
    #endif
    #define FEATURE_POST_TO_HTTP  0 // Disabled

    #ifdef FEATURE_PUT_TO_HTTP
      #undef FEATURE_PUT_TO_HTTP
    #endif
    #define FEATURE_PUT_TO_HTTP  0 // Disabled

    #ifndef PLUGIN_SET_NONE
      #define PLUGIN_SET_NONE
    #endif

    #ifdef FEATURE_SETTINGS_ARCHIVE
        #undef FEATURE_SETTINGS_ARCHIVE
    #endif // if FEATURE_SETTINGS_ARCHIVE
    #define FEATURE_SETTINGS_ARCHIVE  0

    #ifdef FEATURE_TIMING_STATS
        #undef FEATURE_TIMING_STATS
    #endif
    #define FEATURE_TIMING_STATS  0

    #ifdef FEATURE_ZEROFILLED_UNITNUMBER
        #undef FEATURE_ZEROFILLED_UNITNUMBER
    #endif
    #define FEATURE_ZEROFILLED_UNITNUMBER  0

    #if defined(FEATURE_I2C_DEVICE_CHECK)
      #undef FEATURE_I2C_DEVICE_CHECK
    #endif
    #define FEATURE_I2C_DEVICE_CHECK 0 // Disable I2C device check code

    #if defined(FEATURE_I2C_GET_ADDRESS)
      #undef FEATURE_I2C_GET_ADDRESS
    #endif
    #define FEATURE_I2C_GET_ADDRESS 0 // Disable fetching I2C device address

    #ifdef FEATURE_TARSTREAM_SUPPORT
      #undef FEATURE_TARSTREAM_SUPPORT
    #endif
    #define FEATURE_TARSTREAM_SUPPORT   0 // Disable TarFile support for size

    #ifndef USES_P001
        #define USES_P001   // switch
    #endif
    #ifndef USES_P026
//      #define USES_P026   // SysInfo
    #endif
    #ifndef USES_P033
      #define USES_P033   // Dummy
    #endif
    #ifndef USES_P037
//        #define USES_P037   // MQTTImport
    #endif

    #ifndef USES_P004
//        #define USES_P004   // Dallas
    #endif
    #ifndef USES_P005
//        #define USES_P005   // DHT
    #endif

    #ifdef FEATURE_SERVO
      #undef FEATURE_SERVO
    #endif
    #define FEATURE_SERVO 0
    #ifdef FEATURE_RTTTL
      #undef FEATURE_RTTTL
    #endif
    #define FEATURE_RTTTL 0
#endif


// Strip out parts not needed for either MINIMAL_OTA and MEMORY_ANALYSIS
#if defined(BUILD_MINIMAL_OTA) || defined(MEMORY_ANALYSIS)
    #ifndef WEBSERVER_CUSTOM_BUILD_DEFINED
        #ifdef WEBSERVER_TIMINGSTATS
            #undef WEBSERVER_TIMINGSTATS
        #endif
        #ifdef WEBSERVER_SYSVARS
            #undef WEBSERVER_SYSVARS
        #endif
        #ifdef WEBSERVER_NEW_UI
            #undef WEBSERVER_NEW_UI
        #endif
        #ifdef WEBSERVER_I2C_SCANNER
            #undef WEBSERVER_I2C_SCANNER
        #endif
        #ifdef WEBSERVER_CSVVAL
            #undef WEBSERVER_CSVVAL
        #endif
        #ifdef WEBSERVER_METRICS
          #undef WEBSERVER_METRICS
        #endif
        #ifdef WEBSERVER_FAVICON
            #undef WEBSERVER_FAVICON
        #endif
        #ifdef WEBSERVER_CSS
            #undef WEBSERVER_CSS
        #endif
        #ifndef WEBSERVER_EMBED_CUSTOM_CSS
          #ifdef EMBED_ESPEASY_DEFAULT_MIN_CSS
            #undef EMBED_ESPEASY_DEFAULT_MIN_CSS
          #endif
        #endif
        #ifdef WEBSERVER_INCLUDE_JS
            #undef WEBSERVER_INCLUDE_JS
        #endif
        #ifdef WEBSERVER_LOG
            #undef WEBSERVER_LOG
        #endif
        #ifdef WEBSERVER_JSON
            #undef WEBSERVER_JSON
        #endif
        #ifdef WEBSERVER_GITHUB_COPY
            #undef WEBSERVER_GITHUB_COPY
        #endif
        #ifdef WEBSERVER_PINSTATES
            #undef WEBSERVER_PINSTATES
        #endif
        #ifdef WEBSERVER_WIFI_SCANNER
            #undef WEBSERVER_WIFI_SCANNER
        #endif
        #ifdef WEBSERVER_CUSTOM
            #undef WEBSERVER_CUSTOM
        #endif
        #ifdef WEBSERVER_NEW_RULES
            #undef WEBSERVER_NEW_RULES
        #endif
        #ifdef SHOW_SYSINFO_JSON
            #undef SHOW_SYSINFO_JSON
        #endif
        #ifndef WEBSERVER_SYSINFO_MINIMAL
            #define WEBSERVER_SYSINFO_MINIMAL
        #endif

    #endif // WEBSERVER_CUSTOM_BUILD_DEFINED


    // FEATURE_GPIO_USE_ESP8266_WAVEFORM needs about 200 bytes
    //#define FEATURE_GPIO_USE_ESP8266_WAVEFORM 0


    #ifndef LIMIT_BUILD_SIZE
        #define LIMIT_BUILD_SIZE
    #endif
    #ifdef FEATURE_I2C_DEVICE_SCAN
        #undef FEATURE_I2C_DEVICE_SCAN
    #endif // if FEATURE_I2C_DEVICE_SCAN
    #define FEATURE_I2C_DEVICE_SCAN     0   // turn feature off in OTA builds
    #ifdef KEEP_TRIGONOMETRIC_FUNCTIONS_RULES
        #undef KEEP_TRIGONOMETRIC_FUNCTIONS_RULES
    #endif
    #ifndef NOTIFIER_SET_NONE
        #define NOTIFIER_SET_NONE
    #endif
    #ifdef FEATURE_EXT_RTC
        #undef FEATURE_EXT_RTC
    #endif
    #define FEATURE_EXT_RTC 0
    #ifdef FEATURE_EXT_RTC_PCF8583
        #undef FEATURE_EXT_RTC_PCF8583
    #endif
    #define FEATURE_EXT_RTC_PCF8583 0
    #ifdef FEATURE_SYSLOG
    #undef FEATURE_SYSLOG
    #endif
    #define FEATURE_SYSLOG 0
#endif



#ifdef BUILD_NO_DEBUG
    #ifdef WEBSERVER_RULES_DEBUG
        #undef WEBSERVER_RULES_DEBUG
    #endif
#endif


/******************************************************************************\
 * IR plugins *****************************************************************
\******************************************************************************/
// See lib\IRremoteESP8266\src\IRremoteESP8266.h
// Disable all settings like these when not needed:
// #define DECODE_TOSHIBA_AC      true
// #define SEND_TOSHIBA_AC        true
#ifdef PLUGIN_BUILD_IR
    #if !defined(PLUGIN_DESCR) && !defined(PLUGIN_BUILD_MAX_ESP32)
      #define PLUGIN_DESCR  "IR"
    #endif
    #ifndef USES_P016
      #define USES_P016      // IR
    #endif
    #define P016_SEND_IR_TO_CONTROLLER false //IF true then the JSON replay solution is transmited back to the condroller.
    #ifndef USES_P035
      #define USES_P035      // IRTX
    #endif
    #define P016_P035_USE_RAW_RAW2 //Use the RAW and RAW2 encodings, disabling it saves 3.7Kb
#endif

#ifdef PLUGIN_BUILD_IR_EXTENDED
    #if !defined(PLUGIN_DESCR) && !defined(PLUGIN_BUILD_MAX_ESP32)
        #define PLUGIN_DESCR  "IR Extended"
    #endif // PLUGIN_DESCR
    #ifndef USES_P016
      #define USES_P016      // IR
    #endif
    #define P016_SEND_IR_TO_CONTROLLER false //IF true then the JSON replay solution is transmited back to the condroller.
    #ifndef USES_P035
      #define USES_P035      // IRTX
    #endif
    // The following define is needed for extended decoding of A/C Messages and or using standardised common arguments for controlling all deeply supported A/C units
    #define P016_P035_Extended_AC
    #define P016_P035_USE_RAW_RAW2 //Use the RAW and RAW2 encodings, disabling it saves 3.7Kb
    #ifndef ESP8266_1M       // Leaving out Heatpump IR for 1M builds because it won't fit after upgrading IRremoteESP8266 library to v2.8.1
      #define USES_P088      // ToniA IR plugin
    #endif
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
    #define USES_P029      // Output - Domoticz MQTT Helper
    #define PLUGIN_SET_ONLY_TEMP_HUM

    #ifdef USES_P038
      #undef USES_P038   // NeoPixel
    #endif
    #ifdef USES_P043
      #undef USES_P043   // ClkOutput
    #endif
    #ifdef USES_P079
      #undef USES_P079   // Wemos Motoshield
    #endif

#endif

#ifdef PLUGIN_BUILD_IR_EXTENDED_NO_RX
    #if !defined(PLUGIN_DESCR) && !defined(PLUGIN_BUILD_MAX_ESP32)
        #define PLUGIN_DESCR  "IR Extended, no IR RX"
    #endif // PLUGIN_DESCR
    #ifndef USES_P035
      #define USES_P035      // IRTX
    #endif
    // The following define is needed for extended decoding of A/C Messages and or using standardised common arguments for controlling all deeply supported A/C units
    #define P016_P035_Extended_AC
    #define P016_P035_USE_RAW_RAW2 //Use the RAW and RAW2 encodings, disabling it saves 3.7Kb
    #define USES_P088      //ToniA IR plugin
#endif

/******************************************************************************\
 * Devices ********************************************************************
\******************************************************************************/

// Itead ----------------------------
#ifdef PLUGIN_SET_SONOFF_BASIC
    #define PLUGIN_DESCR  "Sonoff Basic"

    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
#endif

#ifdef PLUGIN_SET_SONOFF_TH1x
    #define PLUGIN_DESCR  "Sonoff TH10/TH16"

    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
    #define PLUGIN_SET_ONLY_TEMP_HUM
#endif

#ifdef PLUGIN_SET_SONOFF_POW
    #ifndef PLUGIN_DESCR
        #define PLUGIN_DESCR  "Sonoff POW R1/R2"
    #endif

    #define CONTROLLER_SET_STABLE
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
    #define USES_P076   // HLW8012   in POW r1
    // Needs CSE7766 Energy sensor, via Serial RXD 4800 baud 8E1 (GPIO1), TXD (GPIO3)
    #define USES_P077	  // CSE7766   in POW R2
    #define USES_P081   // Cron
    #ifdef ESP8266_4M
      #define FEATURE_ADC_VCC 1
      #define USES_P002   // ADC with FEATURE_ADC_VCC=1 to measure ESP3v3
      #define CONTROLLER_SET_ALL
      #ifndef FEATURE_PLUGIN_STATS
          #define FEATURE_PLUGIN_STATS  1
      #endif
      #ifndef FEATURE_CHART_JS
          #define FEATURE_CHART_JS  1
      #endif
      #ifndef FEATURE_RULES_EASY_COLOR_CODE
          #define FEATURE_RULES_EASY_COLOR_CODE 1
      #endif
      #ifndef FEATURE_SETTINGS_ARCHIVE
        #define FEATURE_SETTINGS_ARCHIVE  1
      #endif
      #ifndef SHOW_SYSINFO_JSON
        #define SHOW_SYSINFO_JSON 1
      #endif
      #ifndef FEATURE_TIMING_STATS                  
        #define FEATURE_TIMING_STATS 1
      #endif
      #ifndef FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 
        #define FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 1
      #endif
      #ifdef BUILD_NO_DEBUG
        #undef BUILD_NO_DEBUG
      #endif
      // TD-er: 2026/04/06  mDNS is still as stable as a drunk man on roller skates, better not use it
//      #define FEATURE_MDNS  1
      #define FEATURE_CUSTOM_PROVISIONING 1
      #define FEATURE_DOWNLOAD 1
    #endif
#endif

#ifdef PLUGIN_SET_SONOFF_S2x
    #define PLUGIN_DESCR  "Sonoff S20/22/26"

    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
#endif

#ifdef PLUGIN_SET_SONOFF_4CH
    #define PLUGIN_DESCR  "Sonoff 4CH"
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
#endif

#ifdef PLUGIN_SET_SONOFF_TOUCH
    #define PLUGIN_DESCR  "Sonoff Touch"
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
#endif

// Shelly ----------------------------
#ifdef PLUGIN_SET_SHELLY_1
    #define PLUGIN_DESCR  "Shelly 1"

    #define PLUGIN_SET_ONLY_SWITCH
    #define CONTROLLER_SET_STABLE
    #define NOTIFIER_SET_STABLE
    #define USES_P004   // DS18B20
#endif

#ifdef PLUGIN_SET_SHELLY_PLUG_S
    #define PLUGIN_DESCR  "Shelly PLUG-S"

    #define PLUGIN_SET_ONLY_SWITCH
    #define CONTROLLER_SET_STABLE
    #define NOTIFIER_SET_STABLE
    #define USES_P076   // HLW8012   in POW r1
    #define USES_P077	  // CSE7766   in POW R2
    #define USES_P081   // Cron
#endif

// Easy ----------------------------
#ifdef PLUGIN_SET_EASY_TEMP
    #define PLUGIN_DESCR  "Temp Hum"
    #define PLUGIN_SET_ONLY_TEMP_HUM
#endif

#ifdef PLUGIN_SET_EASY_CARBON
    #define PLUGIN_DESCR  "Carbon"
    #define PLUGIN_SET_NONE
    #define USES_P052   // SenseAir
#endif

/*
#ifdef PLUGIN_SET_EASY_NEXTION
    #define PLUGIN_SET_ONLY_SWITCH
    //#define USES_Pxxx   // Nextion
#endif
*/

#ifdef PLUGIN_SET_EASY_OLED1
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
    #define USES_P036   // FrameOLED
#endif

#ifdef PLUGIN_SET_EASY_OLED2
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
    #define USES_P023   // OLED
#endif

#ifdef PLUGIN_SET_EASY_RELAY
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
#endif

// LedStrips ----------------------------
#ifdef PLUGIN_SET_H801
    #define PLUGIN_SET_ONLY_LEDSTRIP
#endif

#ifdef PLUGIN_SET_MAGICHOME
    #define PLUGIN_SET_ONLY_LEDSTRIP
#endif

#ifdef PLUGIN_SET_MAGICHOME_IR
    #define PLUGIN_SET_ONLY_LEDSTRIP
    #ifndef USES_P016
      #define USES_P016      // IR
    #endif

#endif


// Generic ESP32 -----------------------------
#ifdef PLUGIN_SET_GENERIC_ESP32
    #define PLUGIN_DESCR  "Generic ESP32"

    #ifndef ESP32
        #define ESP32
    #endif
    #ifdef ESP8266
        #undef ESP8266
    #endif
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
    #define USES_P036   // FrameOLED
    #define USES_P027   // INA219
    #define USES_P028   // BME280
#endif

/*
#if defined(PLUGIN_SET_COLLECTION_A_ESP32)
# ifndef LIMIT_BUILD_SIZE 
#define LIMIT_BUILD_SIZE 
#endif
#endif
*/

// Reduce build size for Collection builds
#if defined(PLUGIN_SET_COLLECTION_A_ESP32) || defined(PLUGIN_SET_COLLECTION_B_ESP32) || defined(PLUGIN_SET_COLLECTION_C_ESP32) || defined(PLUGIN_SET_COLLECTION_D_ESP32) || defined(PLUGIN_SET_COLLECTION_E_ESP32) || defined(PLUGIN_SET_COLLECTION_F_ESP32) || defined(PLUGIN_SET_COLLECTION_G_ESP32)
# ifndef BUILD_NO_DEBUG
#  define BUILD_NO_DEBUG
# endif
# ifdef FEATURE_NETWORK_STATS
# undef FEATURE_NETWORK_STATS
# endif
# define FEATURE_NETWORK_STATS   0
# ifdef FEATURE_PPP_MODEM
# undef FEATURE_PPP_MODEM
# endif
# define FEATURE_PPP_MODEM        0
#ifndef P036_LIMIT_BUILD_SIZE
  #define P036_LIMIT_BUILD_SIZE // Reduce build size for P036 (FramedOLED) only
#endif
#endif

#ifdef PLUGIN_SET_COLLECTION_ESP32
  #if !defined(PLUGIN_SET_COLLECTION_B_ESP32) && !defined(PLUGIN_SET_COLLECTION_C_ESP32) && !defined(PLUGIN_SET_COLLECTION_D_ESP32) && !defined(PLUGIN_SET_COLLECTION_E_ESP32) && !defined(PLUGIN_SET_COLLECTION_F_ESP32) && !defined(PLUGIN_SET_COLLECTION_G_ESP32) && !defined(PLUGIN_SET_COLLECTION_H_ESP32)
    #ifndef PLUGIN_DESCR // COLLECTION_A_ESP32_IRExt also passes here
      #define PLUGIN_DESCR  "Collection_A ESP32"
    #endif
    #define  PLUGIN_SET_COLLECTION_A
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  #if !defined(PLUGIN_BUILD_MAX_ESP32)
    #ifndef BUILD_NO_DEBUG
      #define BUILD_NO_DEBUG
    #endif
    #ifndef P036_LIMIT_BUILD_SIZE
      #define P036_LIMIT_BUILD_SIZE
    #endif
  #endif // if !defined(PLUGIN_BUILD_MAX_ESP32)
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_SET_COLLECTION_B_ESP32
  #ifndef PLUGIN_DESCR // COLLECTION_B_ESP32_IRExt also passes here
    #define PLUGIN_DESCR  "Collection_B ESP32"
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  PLUGIN_SET_COLLECTION_B
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_SET_COLLECTION_C_ESP32
  #ifndef PLUGIN_DESCR // COLLECTION_C_ESP32_IRExt also passes here
    #define PLUGIN_DESCR  "Collection_C ESP32"
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  #if !defined(PLUGIN_BUILD_MAX_ESP32)
    #ifndef P037_LIMIT_BUILD_SIZE
      #define P037_LIMIT_BUILD_SIZE // Reduce build size for P037 (MQTT Import) only
    #endif
  #endif // if !defined(PLUGIN_BUILD_MAX_ESP32)
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  PLUGIN_SET_COLLECTION_C
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_SET_COLLECTION_D_ESP32
  #ifndef PLUGIN_DESCR // COLLECTION_D_ESP32_IRExt also passes here
    #define PLUGIN_DESCR  "Collection_D ESP32"
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  PLUGIN_SET_COLLECTION_D
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_SET_COLLECTION_E_ESP32
  #ifndef PLUGIN_DESCR // COLLECTION_E_ESP32_IRExt also passes here
    #define PLUGIN_DESCR  "Collection_E ESP32"
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  PLUGIN_SET_COLLECTION_E
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_SET_COLLECTION_F_ESP32
  #ifndef PLUGIN_DESCR // COLLECTION_F_ESP32_IRExt also passes here
    #define PLUGIN_DESCR  "Collection_F ESP32"
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  PLUGIN_SET_COLLECTION_F
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_SET_COLLECTION_G_ESP32
  #ifndef PLUGIN_DESCR // COLLECTION_G_ESP32_IRExt also passes here
    #define PLUGIN_DESCR  "Collection_G ESP32"
  #endif
  #ifndef BUILD_NO_DEBUG
    #define BUILD_NO_DEBUG
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  PLUGIN_SET_COLLECTION_G
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_SET_COLLECTION_H_ESP32
  #ifndef PLUGIN_DESCR // COLLECTION_H_ESP32_IRExt also passes here
    #define PLUGIN_DESCR  "Collection_H ESP32"
  #endif
  #ifndef ESP32
    #define ESP32
  #endif
  #ifdef ESP8266
    #undef ESP8266
  #endif
  // Undefine contradictionary defines
  #ifdef PLUGIN_SET_NONE
    #undef PLUGIN_SET_NONE
  #endif
  #ifdef PLUGIN_SET_ONLY_SWITCH
    #undef PLUGIN_SET_ONLY_SWITCH
  #endif
  #ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #undef PLUGIN_SET_ONLY_TEMP_HUM
  #endif
  #define  PLUGIN_SET_COLLECTION
  #define  PLUGIN_SET_COLLECTION_H
  #define  CONTROLLER_SET_STABLE
  #define  CONTROLLER_SET_COLLECTION
  #define  NOTIFIER_SET_STABLE
  #define  PLUGIN_SET_STABLE     // add stable
#endif

#ifdef PLUGIN_BUILD_MAX_ESP32
    #ifndef PLUGIN_DESCR
      #define PLUGIN_DESCR  "MAX ESP32"
    #endif
    #ifndef ESP32
        #define ESP32
    #endif
    #ifdef ESP8266
        #undef ESP8266
    #endif

    #define PLUGIN_SET_MAX
    #define CONTROLLER_SET_ALL
    #define NOTIFIER_SET_ALL
    #ifndef PLUGIN_ENERGY_COLLECTION
        #define PLUGIN_ENERGY_COLLECTION
    #endif
    #ifndef PLUGIN_DISPLAY_A_COLLECTION
        #define PLUGIN_DISPLAY_A_COLLECTION
    #endif
    #ifndef PLUGIN_DISPLAY_B_COLLECTION
        #define PLUGIN_DISPLAY_B_COLLECTION
    #endif
    #ifndef PLUGIN_CLIMATE_A_COLLECTION
      #define PLUGIN_CLIMATE_A_COLLECTION
    #endif
    #ifndef PLUGIN_CLIMATE_B_COLLECTION
      #define PLUGIN_CLIMATE_B_COLLECTION
    #endif
    #ifndef PLUGIN_NEOPIXEL_COLLECTION
        #define PLUGIN_NEOPIXEL_COLLECTION
    #endif
    #ifndef FEATURE_PLUGIN_STATS
        #define FEATURE_PLUGIN_STATS  1
    #endif
    #ifndef FEATURE_NETWORK_STATS
        #define FEATURE_NETWORK_STATS         1
    #endif
    #ifndef FEATURE_NETWORK_TRAFFIC_COUNT
        #define FEATURE_NETWORK_TRAFFIC_COUNT 1
    #endif
    #if defined(FEATURE_CHART_JS) && !FEATURE_CHART_JS
    #undef FEATURE_CHART_JS
    #endif
    #ifndef FEATURE_CHART_JS
        #define FEATURE_CHART_JS  1
    #endif
    #ifndef FEATURE_RULES_EASY_COLOR_CODE
        #define FEATURE_RULES_EASY_COLOR_CODE 1
    #endif
    #define FEATURE_MQTT_TLS 1
    #define FEATURE_EMAIL_TLS 1
    #define FEATURE_HTTP_TLS 1

    #ifdef FEATURE_CUSTOM_PROVISIONING
        #undef FEATURE_CUSTOM_PROVISIONING
    #endif
    #define FEATURE_CUSTOM_PROVISIONING 1

    #ifdef FEATURE_CUSTOM_PROVISIONING
        #undef FEATURE_CUSTOM_PROVISIONING
    #endif
    // FIXME TD-er: Should this be enabled on non-Custom builds???
    #define FEATURE_CUSTOM_PROVISIONING 1


    // See also PLUGIN_SET_MAX section at end, to include any disabled plugins from other definitions
    // See also PLUGIN_SET_COLLECTION_ESP32 section at end,
    // where incompatible plugins will be disabled.
    // TODO : Check compatibility of plugins for ESP32 board.
#endif


// Generic ------------------------------------
#ifdef PLUGIN_SET_GENERIC_1M
    #define PLUGIN_SET_NONE
    // TODO : small list of common plugins to fit in 1M
#endif

// Ventus W266 --------------------------------
#ifdef PLUGIN_SET_VENTUS_W266
    #define PLUGIN_SET_ONLY_SWITCH
    #define PLUGIN_BUILD_DISABLED
    #define USES_P046      // Hardware	P046_VentusW266.ino
#endif


#ifdef PLUGIN_SET_LC_TECH_RELAY_X2
    #define CONTROLLER_SET_STABLE
    #define PLUGIN_SET_ONLY_SWITCH
    #define NOTIFIER_SET_STABLE
    #define USES_P026    // Sysinfo
    #define USES_P029    // Domoticz MQTT Helper
    #define USES_P033    // Dummy
    #define USES_P037    // MQTT import
    #define USES_P081    // Cron
    #define USES_P091    // Ser Switch
#endif



/******************************************************************************\
 * "ONLY" shorcuts ************************************************************
\******************************************************************************/
#ifdef PLUGIN_SET_ONLY_SWITCH
    #ifndef PLUGIN_SET_NONE
        #define PLUGIN_SET_NONE
    #endif
    #ifndef USES_P001
        #define USES_P001   // switch
    #endif
    #ifndef USES_P003
//        #define USES_P003   // pulse
    #endif
    #ifndef USES_P026
      #define USES_P026   // SysInfo
    #endif
    #ifndef USES_P033
      #define USES_P033   // Dummy
    #endif
    #ifndef USES_P037
        #define USES_P037   // MQTTImport
    #endif
#endif

#ifdef PLUGIN_SET_ONLY_TEMP_HUM
    #ifndef PLUGIN_SET_NONE
        #define PLUGIN_SET_NONE
    #endif
    #ifndef USES_P004
        #define USES_P004   // Dallas
    #endif
    #ifndef USES_P005
        #define USES_P005   // DHT
    #endif
    #ifndef USES_P014
        #define USES_P014   // SI7021
    #endif
    #ifndef USES_P028
        #define USES_P028   // BME280
    #endif
    #ifndef USES_P034
        #define USES_P034   // DHT12
    #endif
#endif

#ifdef PLUGIN_SET_ONLY_LEDSTRIP
    #ifndef PLUGIN_SET_NONE
        #define PLUGIN_SET_NONE
    #endif
    #ifndef USES_P141
        #define USES_P141   // LedStrip
    #endif
    #ifndef USES_P037
        #define USES_P037   // MQTTImport
    #endif
#endif


/******************************************************************************\
 * Main Families **************************************************************
\******************************************************************************/

// NONE #####################################
#ifdef PLUGIN_SET_NONE
  #ifdef PLUGIN_SET_STABLE
    #undef PLUGIN_SET_STABLE
  #endif
  #ifdef PLUGIN_SET_COLLECTION
    #undef PLUGIN_SET_COLLECTION
  #endif
  #ifdef PLUGIN_SET_COLLECTION_A
    #undef PLUGIN_SET_COLLECTION_A
  #endif
  #ifdef PLUGIN_SET_COLLECTION_B
    #undef PLUGIN_SET_COLLECTION_B
  #endif
  #ifdef PLUGIN_SET_COLLECTION_C
    #undef PLUGIN_SET_COLLECTION_C
  #endif
  #ifdef PLUGIN_SET_COLLECTION_D
    #undef PLUGIN_SET_COLLECTION_D
  #endif
  #ifdef PLUGIN_SET_COLLECTION_E
    #undef PLUGIN_SET_COLLECTION_E
  #endif
  #ifdef PLUGIN_SET_COLLECTION_F
    #undef PLUGIN_SET_COLLECTION_F
  #endif
  #ifdef PLUGIN_SET_COLLECTION_G
    #undef PLUGIN_SET_COLLECTION_G
  #endif
  #ifdef PLUGIN_SET_COLLECTION_H
    #undef PLUGIN_SET_COLLECTION_H
  #endif
  #ifdef PLUGIN_SET_EXPERIMENTAL
    #undef PLUGIN_SET_EXPERIMENTAL
  #endif
#endif


#ifdef CONTROLLER_SET_NONE
  #ifdef CONTROLLER_SET_STABLE
    #undef CONTROLLER_SET_STABLE
  #endif
  #ifdef CONTROLLER_SET_COLLECTION
    #undef CONTROLLER_SET_COLLECTION
  #endif
  #ifdef CONTROLLER_SET_EXPERIMENTAL
    #undef CONTROLLER_SET_EXPERIMENTAL
  #endif
#endif


#ifdef NOTIFIER_SET_NONE
  #ifdef NOTIFIER_SET_STABLE
    #undef NOTIFIER_SET_STABLE
  #endif
  #ifdef NOTIFIER_SET_COLLECTION
    #undef NOTIFIER_SET_COLLECTION
  #endif
  #ifdef NOTIFIER_SET_EXPERIMENTAL
    #undef NOTIFIER_SET_EXPERIMENTAL
  #endif
#endif

// ALL ###########################################
#ifdef PLUGIN_SET_ALL
  #ifndef PLUGIN_SET_STABLE
    #define PLUGIN_SET_STABLE
  #endif
  #ifndef PLUGIN_SET_COLLECTION
    #define PLUGIN_SET_COLLECTION
  #endif
  #ifndef PLUGIN_SET_EXPERIMENTAL
    #define PLUGIN_SET_EXPERIMENTAL
  #endif
#endif


#ifdef CONTROLLER_SET_ALL
  #ifndef CONTROLLER_SET_STABLE
    #define CONTROLLER_SET_STABLE
  #endif
  #ifndef CONTROLLER_SET_COLLECTION
    #define CONTROLLER_SET_COLLECTION
  #endif
  #ifndef CONTROLLER_SET_EXPERIMENTAL
    #define CONTROLLER_SET_EXPERIMENTAL
  #endif
#endif


#ifdef NOTIFIER_SET_ALL
  #ifndef NOTIFIER_SET_STABLE
    #define NOTIFIER_SET_STABLE
  #endif
  #ifndef NOTIFIER_SET_COLLECTION
    #define NOTIFIER_SET_COLLECTION
  #endif
  #ifndef NOTIFIER_SET_EXPERIMENTAL
    #define NOTIFIER_SET_EXPERIMENTAL
  #endif
#endif

// MAX ###########################################
#ifdef PLUGIN_SET_MAX
  #ifndef PLUGIN_SET_STABLE
    #define PLUGIN_SET_STABLE
  #endif
  #ifndef PLUGIN_SET_COLLECTION
    #define PLUGIN_SET_COLLECTION
  #endif
  #ifndef PLUGIN_SET_COLLECTION_A
    #define PLUGIN_SET_COLLECTION_A
  #endif
  #ifndef PLUGIN_SET_COLLECTION_B
    #define PLUGIN_SET_COLLECTION_B
  #endif
  #ifndef PLUGIN_SET_COLLECTION_C
    #define PLUGIN_SET_COLLECTION_C
  #endif
  #ifndef PLUGIN_SET_COLLECTION_D
    #define PLUGIN_SET_COLLECTION_D
  #endif
  #ifndef PLUGIN_SET_COLLECTION_E
    #define PLUGIN_SET_COLLECTION_E
  #endif
  #ifndef PLUGIN_SET_COLLECTION_F
    #define PLUGIN_SET_COLLECTION_F
  #endif
  #ifndef PLUGIN_SET_COLLECTION_G
    #define PLUGIN_SET_COLLECTION_G
  #endif
  #ifndef PLUGIN_SET_COLLECTION_H
    #define PLUGIN_SET_COLLECTION_H
  #endif
#endif




// STABLE #####################################
#ifdef PLUGIN_SET_STABLE
    #ifndef FEATURE_SERVO
      #define FEATURE_SERVO 1
    #endif
    #ifdef FEATURE_RTTTL
      #undef FEATURE_RTTTL
    #endif
    #define FEATURE_RTTTL 1

    #define USES_P001   // Switch
    #define USES_P002   // ADC
    #define USES_P003   // Pulse
    #define USES_P004   // Dallas
    #define USES_P005   // DHT
    #define USES_P006   // BMP085
    #define USES_P007   // PCF8591
    #define USES_P008   // RFID
    #define USES_P009   // MCP

    #define USES_P010   // BH1750
    #ifndef ESP8266_1M
      #define USES_P011   // PME (2024-08-13: moved to Collection builds)
    #endif
    #define USES_P012   // LCD
    #define USES_P013   // HCSR04
    #define USES_P014   // SI7021
    #define USES_P015   // TSL2561
//    #define USES_P016   // IR
    #define USES_P017   // PN532
    #define USES_P018   // Dust
    #define USES_P019   // PCF8574

    #define USES_P020   // Ser2Net
    #define USES_P021   // Level
    #define USES_P022   // PCA9685
    #define USES_P023   // OLED
    #define USES_P024   // MLX90614
    #define USES_P025   // ADS1x15
    #define USES_P026   // SysInfo
    #define USES_P027   // INA219
    #define USES_P028   // BME280
    #define USES_P029   // Output

    #define USES_P031   // SHT1X
    #define USES_P032   // MS5611
    #define USES_P033   // Dummy
    #define USES_P034   // DHT12
//    #define USES_P035   // IRTX
#ifndef ESP8266_1M
    #define USES_P036   // FrameOLED
#endif
    #define USES_P037   // MQTTImport
    #define USES_P038   // NeoPixel
    #define USES_P039   // Environment - Thermocouple

    #define USES_P040   // RFID - ID12LA/RDM6300
    // FIXME TD-er: Disabled NeoClock and Candle plugin to make builds fit in max bin size.
//    #define USES_P041   // NeoClock
//    #define USES_P042   // Candle
    #define USES_P043   // ClkOutput
    #define USES_P044   // P1WifiGateway

    #define USES_P049   // MHZ19

    #define USES_P052   // SenseAir
    #define USES_P053   // PMSx003

    #define USES_P056   // SDS011-Dust
    #define USES_P059   // Encoder

    #define USES_P063   // TTP229_KeyPad
    #define USES_P073   // 7DGT
    #define USES_P079   // Wemos Motoshield

    #if defined(SOC_DAC_SUPPORTED) && SOC_DAC_SUPPORTED // Only supported on ESP32 and ESP32-S2
      #define USES_P152 // ESP32 DAC
    #endif
    #if !defined(USES_P180) && defined(ESP32)
      #define USES_P180   // Generic - I2C Generic
    #endif
#endif


#ifdef CONTROLLER_SET_STABLE
  #if !FEATURE_NO_HTTP_CLIENT
    #define USES_C001   // Domoticz HTTP
  #endif
    #define USES_C002   // Domoticz MQTT
    #define USES_C003   // Nodo telnet
    #define USES_C004   // ThingSpeak
    #define USES_C005   // Home Assistant (openHAB) MQTT
    #define USES_C006   // PiDome MQTT
    #define USES_C007   // Emoncms
  #if !FEATURE_NO_HTTP_CLIENT
    #define USES_C008   // Generic HTTP
  #endif
    #define USES_C009   // FHEM HTTP
    #define USES_C010   // Generic UDP
    #define USES_C013   // ESPEasy P2P network
#endif


#ifdef NOTIFIER_SET_STABLE
    #define USES_N001   // Email
    #define USES_N002   // Buzzer

    #ifdef NOTIFIER_SET_NONE
      #undef NOTIFIER_SET_NONE
    #endif
#endif

#if defined(PLUGIN_SET_COLLECTION) || defined(PLUGIN_SET_COLLECTION_A) || defined(PLUGIN_SET_COLLECTION_B) || defined(PLUGIN_SET_COLLECTION_C) || defined(PLUGIN_SET_COLLECTION_D) || defined(PLUGIN_SET_COLLECTION_E) || defined(PLUGIN_SET_COLLECTION_F) || defined(PLUGIN_SET_COLLECTION_G) || defined(PLUGIN_SET_COLLECTION_H)
  #if !defined(PLUGIN_SET_MAX) && !defined(ESP32)
    #ifndef LIMIT_BUILD_SIZE
      #define LIMIT_BUILD_SIZE
    #endif
    #ifndef NOTIFIER_SET_NONE
      #define NOTIFIER_SET_NONE
    #endif
    #ifdef USES_N001
      #undef USES_N001   // Email
    #endif
    #ifdef USES_N002
      #undef USES_N002   // Buzzer
    #endif
    
    // Do not include large blobs but fetch them from CDN
    #ifndef WEBSERVER_USE_CDN_JS_CSS
      #define WEBSERVER_USE_CDN_JS_CSS
    #endif
  #endif
  #define KEEP_I2C_MULTIPLEXER
#endif

// COLLECTIONS #####################################
#ifdef PLUGIN_SET_COLLECTION
    #define USES_P045   // MPU6050
    #define USES_P047   // I2C_soil_misture
    #define USES_P048   // Motoshield_v2

    #define USES_P050   // TCS34725
    #define USES_P051   // AM2320
    #define USES_P054   // DMX512
    #define USES_P055   // Chiming
    #define USES_P057   // HT16K33_LED
    #define USES_P058   // HT16K33_KeyPad

    #define USES_P060   // MCP3221
    #define USES_P061   // Keypad
    #define USES_P062   // MPR121_KeyPad

    #define USES_P064   // APDS9960
    #define USES_P065   // DRF0299
    #define USES_P066   // VEML6040

    #define USES_P075   // Nextion
    //#define USES_P076   // HLW8012   in POW r1
    // Needs CSE7766 Energy sensor, via Serial RXD 4800 baud 8E1 (GPIO1), TXD (GPIO3)
    //#define USES_P077	  // CSE7766   in POW R2
    //#define USES_P078   // Eastron Modbus Energy meters
    #define USES_P081   // Cron
    #define USES_P082   // GPS
    #define USES_P089   // Ping
    #if !defined(USES_P095) && defined(ESP32) && !defined(PLUGIN_BUILD_IR_EXTENDED)
//      #define USES_P095   // TFT ILI9xxx
    #endif
    #if !defined(PLUGIN_BUILD_NORMAL_IRext)
      // IRext builds do need quite a lot of build space
      // Also it is quite unlikely those are running from a battery powered unit
      // which are the boards that need these power management ICs ("PMIC")
      #if !defined(USES_P137) && defined(ESP32)
        #define USES_P137   // AXP192
      #endif
      #if !defined(USES_P138) && defined(ESP32)
        #define USES_P138   // IP5306
      #endif
      #if !defined(USES_P139) && defined(ESP32)
        #define USES_P139   // AXP2101
      #endif
      #if !defined(USES_P157) && defined(ESP32)
        #define USES_P157   // HT16K33 14 segment
      #endif
    #endif
    #if !defined(USES_P180) && defined(ESP32)
      #define USES_P180   // Generic - I2C Generic
    #endif
    // Remove plugins from 'collection' builds which rely on the neopixel library
    // to make sure those builds will fit again.
    #ifdef USES_P038
    #undef USES_P038
    #endif
#endif

#ifdef PLUGIN_SET_COLLECTION_A

    #define USES_P067   // HX711_Load_Cell
    #define USES_P068   // SHT3x

    #define USES_P070   // NeoPixel_Clock
    #define USES_P071   // Kamstrup401
    #define USES_P072   // HDC1000/HDC1008/HDC1010/HDC1050/HDC1080
    #define USES_P074   // TSL2561

    #define USES_P080   // iButton Sensor  DS1990A
    #define USES_P083   // SGP30
    #define USES_P084   // VEML6070
    #define USES_P086   // Receiving values according Homie convention. Works together with C014 Homie controller

    #define USES_P090   // CCS811 TVOC/eCO2 Sensor

    //#define USES_P095  // TFT ILI9341
    //#define USES_P096  // eInk   (Needs lib_deps = Adafruit GFX Library, LOLIN_EPD )
    #define USES_P097   // Touch (ESP32)
    #ifdef ESP32
        #define USES_P098   // PWM motor  (relies on iRAM, cannot be combined with all other plugins)
    #endif
    //#define USES_P099   // XPT2046 Touchscreen
    #define USES_P105   // AHT10/20/21
    #define USES_P134   // A02YYUW
#endif // ifdef PLUGIN_SET_COLLECTION_A

#ifdef PLUGIN_SET_COLLECTION_B
    #define USES_P069   // LM75A

    #define USES_P100   // Pulse Counter - DS2423
    #define USES_P101   // Wake On Lan
    #define USES_P103   // Atlas Scientific EZO Sensors (pH, ORP, EZO, DO)
    #define USES_P106   // BME680
    #define USES_P107   // SI1145 UV index
    #define USES_P108   // DDS238-x ZN MODBUS energy meter (was P224 in the Playground)
    // FIXME TD-er: Disabled due to build size
    //#define USES_P109   // ThermoOLED
    #define USES_P110   // VL53L0X Time of Flight sensor
    #define USES_P113   // VL53L1X ToF
#endif // ifdef PLUGIN_SET_COLLECTION_B

#ifdef PLUGIN_SET_COLLECTION_C
    #define USES_P085   // AcuDC24x
    #define USES_P087   // Serial Proxy

    #define USES_P091   // SerSwitch
    #define USES_P092   // DL-Bus

    #define USES_P111   // RC522 RFID reader
    #define USES_P143   // I2C Rotary encoders
#endif // ifdef PLUGIN_SET_COLLECTION_C

#ifdef PLUGIN_SET_COLLECTION_D
    #define USES_P093   // Mitsubishi Heat Pump
    // #ifdef ESP32
    //   #define USES_P094  // CUL Reader
    // #endif
    #ifndef USES_P098
      #define USES_P098   // PWM motor
    #endif
    #define USES_P114  // VEML6075 UVA/UVB sensor
    #define USES_P115  // Fuel Gauge MAX1704x
    #define USES_P117  // SCD30
    #define USES_P124  // I2C MultiRelay
    #define USES_P127  // CDM7160
#endif // ifdef PLUGIN_SET_COLLECTION_D

#ifdef PLUGIN_SET_COLLECTION_E
    #define USES_P119   // ITG3205 Gyro
    #define USES_P120   // ADXL345 I2C
    #define USES_P121   // HMC5883L
    #define USES_P125   // ADXL345 SPI
    #define USES_P126  // 74HC595 Shift register
    #define USES_P129   // 74HC165 Input shiftregisters
    #define USES_P135   // SCD4x
    #define USES_P144   // Dust - PM1006(K) (Vindriktning)
    #define USES_P133     // LTR390 UV
#endif // ifdef PLUGIN_SET_COLLECTION_E

#ifdef PLUGIN_SET_COLLECTION_F
  #ifndef USES_P112
    #define USES_P112   // AS7265x 
  #endif
  #ifndef USES_P122
    #define USES_P122   // SHT2x 
  #endif
  // Disable Itho when using second heap as it no longer fits.
  #if !defined(USES_P118) && !defined(USE_SECOND_HEAP)
    #define USES_P118 // Itho ventilation control
  #endif
  #ifndef USES_P145
    #define USES_P145   // gasses MQxxx (MQ135, MQ3, etc)
  #endif
  #ifndef USES_P147
    #define USES_P147   // Gases - SGP4x CO2
  #endif
  #ifndef USES_P150
    #define USES_P150   // TMP117 Temperature
  #endif
  #ifndef USES_P151
    #define USES_P151   // Environment - I2C Honeywell Pressure
  #endif
  #ifndef USES_P153
    #define USES_P153   // Environment - SHT4x
  #endif

#endif // ifdef PLUGIN_SET_COLLECTION_F

#ifdef PLUGIN_SET_COLLECTION_G
  #ifndef USES_P142
    #define USES_P142   // Position - AS5600
  #endif
  #ifndef USES_P154
    #define USES_P154   // Environment - BMP3xx I2C
  #endif
  #ifndef USES_P172
    #define USES_P172   // Environment - BMP3xx SPI
  #endif
  #ifndef USES_P159
    #define USES_P159   // Presence - LD2410 Radar detection
  #endif
  #ifndef USES_P162
    #define USES_P162   // Output - MCP42xxx Digipot
  #endif
  #ifdef ESP32 // These plugins no longer fit in an ESP8266 build
    #ifndef USES_P163
      #define USES_P163   // Environment - RadSens I2C radiation counter
    #endif
  #endif
  #ifdef ESP32
    #ifndef USES_P105
      #define USES_P105
    #endif
  #endif
  #ifndef USES_P164
    #define USES_P164   // Gases - ENS16x TVOC\eCO2
  #endif
  #ifndef USES_P166
    #define USES_P166   // Output - GP8403 DAC 0-10V
  #endif
  #ifndef USES_P168
    #define USES_P168   // Light - VEML6030/VEML7700
  #endif
  #ifndef USES_P170
    #define USES_P170   // Input - I2C Liquid level sensor
  #endif
#endif // ifdef PLUGIN_SET_COLLECTION_G

#ifdef PLUGIN_SET_COLLECTION_H
  #if !defined(USES_P173) && defined(ESP32)
    #define USES_P173   // Environment - SHTC3
  #endif
  #if !defined(USES_P177) && defined(ESP32)
    #define USES_P177   // Environment - I2C XDB401 pressure
  #endif
  #if !defined(USES_P178) && defined(ESP32)
    #define USES_P178   // Extra IO - LU9685 Servo controller
  #endif
#endif // ifdef PLUGIN_SET_COLLECTION_H

// Collection of all energy related plugins.
#ifdef PLUGIN_ENERGY_COLLECTION
  #ifndef PLUGIN_DESCR
    #define PLUGIN_DESCR  "Energy"
  #endif
  #if !defined(LIMIT_BUILD_SIZE) && (defined(ESP8266) || !(ESP_IDF_VERSION_MAJOR > 3))
    // #define LIMIT_BUILD_SIZE // Reduce buildsize (on ESP8266 / pre-IDF4.x) to fit in all Energy plugins
    #define BUILD_NO_DEBUG // Reduce build size without sacrificing features other than some logging
    #ifndef P036_LIMIT_BUILD_SIZE
      #define P036_LIMIT_BUILD_SIZE // Reduce build size for P036 (FramedOLED) only
    #endif
    #ifndef P037_LIMIT_BUILD_SIZE
      #define P037_LIMIT_BUILD_SIZE // Reduce build size for P037 (MQTT Import) only
    #endif
  #endif
   #ifndef USES_P025
     #define USES_P025   // ADS1x15
   #endif
   #ifndef USES_P027
     #define USES_P027   // INA219
   #endif
   #ifndef USES_P076
     #define USES_P076   // HLW8012   in POW r1
   #endif
   #ifndef USES_P077
     // Needs CSE7766 Energy sensor, via Serial RXD 4800 baud 8E1 (GPIO1), TXD (GPIO3)
     #define USES_P077	  // CSE7766   in POW R2
   #endif
   #ifndef USES_P078
     #define USES_P078   // Eastron Modbus Energy meters
   #endif
   #ifndef USES_P085
     #define USES_P085   // AcuDC24x
   #endif
  #if !defined(USES_P087) && defined(ESP32)
    #define USES_P087   // SerialProxy
  #endif
  #ifndef USES_P089
    #define USES_P089 // Ping
  #endif
   #ifndef USES_P093
     #define USES_P093   // Mitsubishi Heat Pump
   #endif
   #ifndef USES_P102
     #define USES_P102   // PZEM-004Tv30
   #endif
   #ifndef USES_P108
     #define USES_P108   // DDS238-x ZN MODBUS energy meter (was P224 in the Playground)
   #endif
   #ifndef USES_P115
     #define USES_P115   // Fuel Gauge MAX1704x
   #endif
   #ifndef USES_P132
     #define USES_P132   // INA3221
   #endif
  #if !defined(USES_P137) && defined(ESP32)
    #define USES_P137   // AXP192
  #endif
  #if !defined(USES_P138) && defined(ESP32)
    #define USES_P138   // IP5306
  #endif
  #if !defined(USES_P139) && defined(ESP32)
    #define USES_P139   // AXP2101
  #endif
   #if !defined(USES_P148) && defined(ESP32)
     #define USES_P148   // Sonoff POWR3xxD and THR3xxD display
   #endif
  #if !defined(USES_P176) && defined(ESP32)
    #define USES_P176   // Communication - Victron VE.Direct
  #endif
  #if !defined(USES_P180) && defined(ESP32)
    #define USES_P180   // Generic - I2C Generic
  #endif

#endif // ifdef PLUGIN_ENERGY_COLLECTION

// Collection of display plugins, set A (non-AdaGFX_Helper).
#ifdef PLUGIN_DISPLAY_A_COLLECTION
  #ifndef PLUGIN_DESCR
    #define PLUGIN_DESCR  "Display A"
  #endif
  #if !defined(LIMIT_BUILD_SIZE) && (defined(ESP8266) || !(ESP_IDF_VERSION_MAJOR > 3))
    #ifndef PLUGIN_BUILD_MAX_ESP32
      #define LIMIT_BUILD_SIZE // Reduce buildsize (on ESP8266 / pre-IDF4.x) to fit in all Display plugins
      #define KEEP_I2C_MULTIPLEXER
      #ifndef P036_LIMIT_BUILD_SIZE
        #define P036_LIMIT_BUILD_SIZE // Reduce build size for P036 (FramedOLED) only
      #endif
      #ifndef P037_LIMIT_BUILD_SIZE
        #define P037_LIMIT_BUILD_SIZE // Reduce build size for P037 (MQTT Import) only
      #endif
      #define NOTIFIER_SET_NONE
      #ifdef USES_N001
        #undef USES_N001   // Email
      #endif
      #ifdef USES_N002
        #undef USES_N002   // Buzzer
      #endif
    #endif
  #endif
  #if defined(ESP8266)
    #if defined(FEATURE_I2C_DEVICE_CHECK)
      #undef FEATURE_I2C_DEVICE_CHECK
    #endif
    #define FEATURE_I2C_DEVICE_CHECK 0 // Disable I2C device check code
    //  #if !defined(FEATURE_TARSTREAM_SUPPORT)
    //    #define FEATURE_TARSTREAM_SUPPORT   0 // Disable TarStream support for size
    //  #endif // FEATURE_TARSTREAM_SUPPORT
  #endif
  #if !defined(FEATURE_SD) && !defined(ESP8266)
    #define FEATURE_SD 1
  #endif
  #ifndef USES_P012
    #define USES_P012   // LCD
  #endif
  #ifndef USES_P023
    #define USES_P023   // OLED
  #endif
  #ifndef USES_P036
    #define USES_P036   // FrameOLED
  #endif
  #ifdef USES_P038
    #undef USES_P038   // DISABLE NeoPixel
  #endif
  #ifdef USES_P041
    #undef USES_P041   // DISABLE NeoClock
  #endif
  #ifdef USES_P042
    #undef USES_P042   // DISABLE Candle
  #endif
  #ifndef USES_P057
    #define USES_P057   // HT16K33_LED
  #endif
  #ifdef USES_P070
    #undef USES_P070   // DISABLE NeoPixel_Clock
  #endif
  #ifndef USES_P075
    #define USES_P075   // Nextion
  #endif
  //  #ifndef USES_P095
  //   #define USES_P095  // TFT ILI9341
  //  #endif
  //  #ifndef USES_P096
  //   #define USES_P096  // eInk   (Needs lib_deps = Adafruit GFX Library, LOLIN_EPD )
  //  #endif
  //  #ifndef USES_P099
  //   #define USES_P099   // XPT2046 Touchscreen
  //  #endif
  #ifndef USES_P104
    // Plugin adds over 40k to build size
    #define USES_P104   // MAX7219 dot matrix
  #endif
  #if !defined(USES_P109) && defined(ESP32)
    #define USES_P109   // ThermoOLED
  #endif
  //  #ifndef USES_P116
  //    #define USES_P116   // ST77xx
  //  #endif
  //  #if !defined(USES_P123) && defined(ESP32)
  //    #define USES_P123   // I2C Touchscreens
  //  #endif
  #if !defined(USES_P137) && defined(ESP32)
    #define USES_P137   // AXP192
  #endif
  #if !defined(USES_P138) && defined(ESP32)
    #define USES_P138   // IP5306
  #endif
  #if !defined(USES_P139) && defined(ESP32)
    #define USES_P139   // AXP2101
  #endif
  // #ifndef USES_P141
  //   #define USES_P141   // PCD8544 Nokia 5110
  // #endif
  #ifndef USES_P143
    #define USES_P143   // I2C Rotary encoders
  #endif
  #if !defined(USES_P148) && defined(ESP32)
    #define USES_P148   // Sonoff POWR3xxD and THR3xxD display
  #endif
  #if !defined(USES_P157) && defined(ESP32)
    #define USES_P157   // Display - HT16K33 14 segment
  #endif
  // #if !defined(USES_P165) && defined(ESP32)
  //   #define USES_P165   // Display - NeoPixel (7-Segment)
  // #endif
  #if !defined(USES_P180) && defined(ESP32)
    #define USES_P180   // Generic - I2C Generic
  #endif
#endif // ifdef PLUGIN_DISPLAY_A_COLLECTION

// Collection of display plugins, set B (AdaGFX_Helper).
#ifdef PLUGIN_DISPLAY_B_COLLECTION
  #ifndef PLUGIN_DESCR
    #define PLUGIN_DESCR  "Display B"
  #endif
  #if !defined(LIMIT_BUILD_SIZE) && (defined(ESP8266) || !(ESP_IDF_VERSION_MAJOR > 3))
    #ifndef PLUGIN_BUILD_MAX_ESP32
      #define LIMIT_BUILD_SIZE // Reduce buildsize (on ESP8266 / pre-IDF4.x) to fit in all Display plugins
      #define KEEP_I2C_MULTIPLEXER
      #ifndef P036_LIMIT_BUILD_SIZE
        #define P036_LIMIT_BUILD_SIZE // Reduce build size for P036 (FramedOLED) only
      #endif
      #ifndef P037_LIMIT_BUILD_SIZE
        #define P037_LIMIT_BUILD_SIZE // Reduce build size for P037 (MQTT Import) only
      #endif
      #define NOTIFIER_SET_NONE
      #ifdef USES_N001
        #undef USES_N001   // Email
      #endif
      #ifdef USES_N002
        #undef USES_N002   // Buzzer
      #endif
    #endif
  #endif
  #if defined(ESP8266)
    #if defined(FEATURE_I2C_DEVICE_CHECK)
      #undef FEATURE_I2C_DEVICE_CHECK
    #endif
    #define FEATURE_I2C_DEVICE_CHECK 0 // Disable I2C device check code
    //  #if !defined(FEATURE_TARSTREAM_SUPPORT)
    //    #define FEATURE_TARSTREAM_SUPPORT   0 // Disable TarStream support for size
    //  #endif // FEATURE_TARSTREAM_SUPPORT
  #endif
  #if !defined(FEATURE_SD) && !defined(ESP8266)
    #define FEATURE_SD 1
  #endif
  #ifdef USES_P012
    #undef USES_P012   // DISABLE LCD
  #endif
  #ifdef USES_P023
    #undef USES_P023   // DISABLE OLED
  #endif
  #ifndef USES_P036
    #define USES_P036   // FrameOLED
  #endif
  #ifdef USES_P038
    #undef USES_P038   // DISABLE NeoPixel
  #endif
  #ifdef USES_P041
    #undef USES_P041   // DISABLE NeoClock
  #endif
  #ifdef USES_P042
    #undef USES_P042   // DISABLE Candle
  #endif
  #ifdef USES_P057
    #undef USES_P057   // DISABLE HT16K33_LED
  #endif
  #ifdef USES_P070
    #undef USES_P070   // DISABLE NeoPixel_Clock
  #endif
  #ifdef USES_P075
    #undef USES_P075   // DISABLE Nextion
  #endif
  #ifndef USES_P095
    #define USES_P095  // TFT ILI9341
  #endif
  #ifndef USES_P096
    #define USES_P096  // eInk   (Needs lib_deps = Adafruit GFX Library, LOLIN_EPD )
  #endif
  #ifndef USES_P099
    #define USES_P099   // XPT2046 Touchscreen
  #endif
  #ifdef USES_P104
    // Plugin adds over 40k to build size
    #undef USES_P104   // DISABLE MAX7219 dot matrix
  #endif
  #if !defined(USES_P109) && defined(ESP32)
    #define USES_P109   // ThermoOLED
  #endif
  #ifndef USES_P116
    #define USES_P116   // ST77xx
  #endif
  #if !defined(USES_P123) && defined(ESP32)
    #define USES_P123   // I2C Touchscreens
  #endif
  #if !defined(USES_P137) && defined(ESP32)
    #define USES_P137   // AXP192
  #endif
  #if !defined(USES_P138) && defined(ESP32)
    #define USES_P138   // IP5306
  #endif
  #if !defined(USES_P139) && defined(ESP32)
    #define USES_P139   // AXP2101
  #endif
  #ifndef USES_P141
    #define USES_P141   // PCD8544 Nokia 5110
  #endif
  #ifndef USES_P143
    #define USES_P143   // I2C Rotary encoders
  #endif
  #if !defined(USES_P148) && defined(ESP32)
    #define USES_P148   // Sonoff POWR3xxD and THR3xxD display
  #endif
  #if !defined(USES_P157) && defined(ESP32)
    #define USES_P157   // Display - HT16K33 14 segment
  #endif
  // #if !defined(USES_P165) && defined(ESP32)
  //   #define USES_P165   // Display - NeoPixel (7-Segment)
  // #endif
  #if !defined(USES_P180) && defined(ESP32)
    #define USES_P180   // Generic - I2C Generic
  #endif

  #if FEATURE_CHART_JS // && defined(ESP8266)
    // Does not fit in build
    #undef FEATURE_CHART_JS
  #endif
  #ifndef FEATURE_CHART_JS
    #if PLUGIN_BUILD_MAX_ESP32
    #define FEATURE_CHART_JS  1
    #else
    #define FEATURE_CHART_JS  0
    #endif
  #endif
#endif // ifdef PLUGIN_DISPLAY_B_COLLECTION

// Collection of climate A plugins.
#ifdef PLUGIN_CLIMATE_A_COLLECTION
  #ifndef PLUGIN_DESCR
    #define PLUGIN_DESCR  "Climate A"
  #endif

  #ifndef BUILD_NO_DEBUG
  #define BUILD_NO_DEBUG
  #endif

  // Features and plugins cherry picked from stable set
  #ifndef FEATURE_SERVO
    #define FEATURE_SERVO 1
  #endif
  #ifndef FEATURE_RTTTL
    #define FEATURE_RTTTL 1
  #endif

  #define USES_P001   // Switch
  #define USES_P002   // ADC
  #define USES_P003   // Pulse
  #define USES_P004   // Dallas
  #define USES_P005   // DHT
  #define USES_P006   // BMP085

  #define USES_P010   // BH1750
  #define USES_P011   // PME
  #define USES_P012   // LCD
  #define USES_P013   // HCSR04
  #define USES_P014   // SI7021
  #define USES_P015   // TSL2561
  #define USES_P018   // Dust
  #define USES_P019   // PCF8574

  #define USES_P021   // Level
  #define USES_P023   // OLED
  #define USES_P024   // MLX90614
  #define USES_P025   // ADS1x15
  #define USES_P026   // SysInfo
  #define USES_P028   // BME280
  #define USES_P029   // Output

  #define USES_P031   // SHT1X
  #define USES_P032   // MS5611
  #define USES_P033   // Dummy
  #define USES_P034   // DHT12
  #define USES_P036   // FrameOLED
  #define USES_P037   // MQTTImport
  #define USES_P038   // NeoPixel
  #define USES_P039   // Environment - Thermocouple

  #define USES_P043   // ClkOutput
  #define USES_P044   // P1WifiGateway
  #define USES_P049   // MHZ19

  #define USES_P052   // SenseAir
  #define USES_P053   // PMSx003
  #define USES_P056   // SDS011-Dust
  #define USES_P059   // Encoder

  #define USES_P073   // 7DGT

  // Enable extra climate-related plugins (CO2/Temp/Hum)
  #ifndef USES_P047
    #define USES_P047 // Soil Moisture
  #endif
  #ifndef USES_P049
    #define USES_P049 // MH-Z19
  #endif
  #ifndef USES_P051
    #define USES_P051 // AM2320
  #endif
  #ifndef USES_P068
    #define USES_P068 // SHT3x
  #endif
  #ifndef USES_P069
    #define USES_P069 // LM75
  #endif
  #ifndef USES_P072
    #define USES_P072 // HCD1080
  #endif
  #ifndef USES_P081
    #define USES_P081 // Cron
  #endif
  #ifndef USES_P083
    #define USES_P083 // SGP30
  #endif
  #ifndef USES_P089
    #define USES_P089 // Ping
  #endif
  #ifndef USES_P090
    #define USES_P090 // CCS811
  #endif
  #ifndef USES_P103
    #define USES_P103 // Atlas EZO
  #endif
  #ifndef USES_P105
    #define USES_P105 // AHT10/20/21
  #endif
  #ifndef USES_P106
    #define USES_P106 // BME680
  #endif
  #ifndef USES_P117
    #define USES_P117 // SCD30
  #endif
  // Disable Itho when using second heap as it no longer fits.
  #if !defined(USES_P118) && !defined(USE_SECOND_HEAP)
    #define USES_P118 // Itho ventilation control
  #endif
  #ifndef USES_P122
    #define USES_P122
  #endif
  #ifndef USES_P127
    #define USES_P127 // CDM7160
  #endif
  #ifndef USES_P133
    #define USES_P133     // LTR390 UV
  #endif
  #ifndef USES_P135
    #define USES_P135 // SCD4x
  #endif
  #if !defined(USES_P137) && defined(ESP32)
    #define USES_P137   // AXP192
  #endif
  #if !defined(USES_P139) && defined(ESP32)
    #define USES_P139   // AXP2101
  #endif
  #ifndef USES_P144
    #define USES_P144   // Dust - PM1006(K) (Vindriktning)
  #endif
  #ifndef USES_P147
    #define USES_P147   // Gases - SGP4x CO2
  #endif
  #ifndef USES_P148
    #define USES_P148   // Sonoff POWR3xxD and THR3xxD display
  #endif
  #ifndef USES_P150
    #define USES_P150   // TMP117 Temperature
  #endif
  #ifndef USES_P151
    #define USES_P151   // Environment - I2C Honeywell Pressure
  #endif
  #ifndef USES_P153
    #define USES_P153   // Environment - SHT4x
  #endif
  #ifndef USES_P154
    #define USES_P154   // Environment - BMP3xx I2C
  #endif
  #ifndef USES_P172
    #define USES_P172   // Environment - BMP3xx SPI
  #endif
  #ifndef USES_P164
    #define USES_P164   // Gases - ENS16x TVOC/eCO2
  #endif
  #ifndef USES_P166
    #define USES_P166   // Output - GP8403 DAC 0-10V
  #endif
  #ifndef USES_P167
    #define USES_P167   // Environment - Sensirion SEN5x / Ikea Vindstyrka
  #endif
  #ifndef USES_P168
    #define USES_P168   // Light - VEML6030/VEML7700
  #endif

  #if !defined(USES_P180) && defined(ESP32)
    #define USES_P180   // Generic - I2C Generic
  #endif

  
  // Controllers
  #ifndef USES_C011
    #define USES_C011   // HTTP Advanced
  #endif

  #ifdef ESP32
    #ifndef USES_C018
//      #define USES_C018 // TTN RN2483
    #endif
    #ifndef USES_C023
      #define USES_C023 // AT-command LoRaWAN
    #endif
  #endif


#endif // ifdef PLUGIN_CLIMATE_A_COLLECTION

#ifdef PLUGIN_CLIMATE_B_COLLECTION
  #ifndef PLUGIN_DESCR
    #define PLUGIN_DESCR  "Climate B"
  #endif

  // Features and plugins cherry picked from stable set
  #ifndef FEATURE_SERVO
    #define FEATURE_SERVO 1
  #endif
  #ifndef FEATURE_RTTTL
    #define FEATURE_RTTTL 1
  #endif

  #define USES_P001   // Switch
  #define USES_P002   // ADC
  #define USES_P003   // Pulse
  #define USES_P004   // Dallas
  #define USES_P005   // DHT
  #define USES_P006   // BMP085

  #define USES_P010   // BH1750
  #define USES_P011   // PME
  #define USES_P012   // LCD
  #define USES_P013   // HCSR04
  #define USES_P014   // SI7021
  #define USES_P015   // TSL2561
  #define USES_P018   // Dust
  #define USES_P019   // PCF8574

  #define USES_P021   // Level
  #define USES_P023   // OLED
  #define USES_P024   // MLX90614
  #define USES_P025   // ADS1x15
  #define USES_P026   // SysInfo
  #define USES_P028   // BME280
  #define USES_P029   // Output

  #define USES_P031   // SHT1X
  #define USES_P032   // MS5611
  #define USES_P033   // Dummy
  #define USES_P034   // DHT12
  #define USES_P036   // FrameOLED
  #define USES_P037   // MQTTImport
  #define USES_P038   // NeoPixel
  #define USES_P039   // Environment - Thermocouple

  #define USES_P043   // ClkOutput
  #define USES_P044   // P1WifiGateway
  #define USES_P049   // MHZ19

  #define USES_P052   // SenseAir
  #define USES_P053   // PMSx003
  #define USES_P056   // SDS011-Dust
  #define USES_P059   // Encoder

  #define USES_P073   // 7DGT

  // Enable extra climate-related plugins (CO2/Temp/Hum)
  #ifndef USES_P047
    #define USES_P047 // Soil Moisture
  #endif

  #if !defined(USES_P169) && defined(ESP32)
    #define USES_P169   // Environment - AS3935 Lightning Detector
  #endif
  #if !defined(USES_P173) // && defined(ESP32)
    #define USES_P173   // Environment - SHTC3
  #endif
  #if !defined(USES_P175) && defined(ESP32)
    #define USES_P175   // Dust - PMSx003i I2C
  #endif
  #if !defined(USES_P177) && defined(ESP32)
    #define USES_P177   // Environment - I2C XDB401 pressure
  #endif
  #if !defined(USES_P178) && defined(ESP32)
    #define USES_P178   // Extra IO - LU9685 Servo controller
  #endif
  #if !defined(USES_P180) && defined(ESP32)
    #define USES_P180   // Generic - I2C Generic
  #endif

  
  // Controllers
  #ifndef USES_C011
    #define USES_C011   // HTTP Advanced
  #endif
  #ifdef ESP32
    #ifndef USES_C018
//      #define USES_C018 // TTN RN2483
    #endif
    #ifndef USES_C023
      #define USES_C023 // AT-command LoRaWAN
    #endif
  #endif
#endif // ifdef PLUGIN_CLIMATE_B_COLLECTION

// Collection of all NeoPixel plugins
#ifdef PLUGIN_NEOPIXEL_COLLECTION
  #ifndef PLUGIN_DESCR
    #define PLUGIN_DESCR  "NeoPixel"
  #endif
  #ifndef BUILD_NO_DEBUG
    #define BUILD_NO_DEBUG
  #endif
  #if !defined(FEATURE_SD) && !defined(ESP8266)
    #define FEATURE_SD  1
  #endif
  #ifndef USES_P038
    #define USES_P038   // NeoPixel
  #endif
  #ifndef USES_P041
    #define USES_P041   // NeoClock
  #endif
  #ifndef USES_P042
    #define USES_P042   // Candle
  #endif
  #ifndef USES_P070
    #define USES_P070   // NeoPixel_Clock
  #endif
  #ifndef USES_P089
    #define USES_P089 // Ping
  #endif
  #ifndef USES_P128
    #define USES_P128   // NeoPixelBusFX
  #endif
  #ifndef USES_P131
    #define USES_P131   // NeoMatrix
    #ifdef ESP32
      #define TOMTHUMB_USE_EXTENDED 1
    #endif
  #endif
  #if !defined(USES_P105) && defined(ESP32)
    #define USES_P105   // AHT10/20/21  (used in TinyTronics Smart Home RGB LED Matrix)
  #endif
  #if !defined(USES_P137) && defined(ESP32)
    #define USES_P137   // AXP192
  #endif
  #if !defined(USES_P139) && defined(ESP32)
    #define USES_P139   // AXP2101
  #endif
  #if FEATURE_PLUGIN_STATS && defined(ESP8266)
    // Does not fit in build
    #undef FEATURE_PLUGIN_STATS
  #endif
  #ifdef ESP8266
    #define FEATURE_PLUGIN_STATS  0
  #endif
  #if FEATURE_CHART_JS // && defined(ESP8266)
    // Does not fit in build
    #undef FEATURE_CHART_JS
  #endif
  #ifndef FEATURE_CHART_JS
    #if PLUGIN_BUILD_MAX_ESP32
    #define FEATURE_CHART_JS  1
    #else
    #define FEATURE_CHART_JS  0
    #endif
  #endif
  #if !defined(USES_P138) && defined(ESP32)
    #define USES_P138   // IP5306
  #endif
  #if !defined(USES_P165) // && defined(ESP32)
    #define USES_P165   // Display - NeoPixel (7-Segment)
  #endif

  #ifndef USES_P180
    #define USES_P180   // Generic - I2C Generic
  #endif

#endif // ifdef PLUGIN_NEOPIXEL_COLLECTION

#ifdef CONTROLLER_SET_COLLECTION
  #ifndef USES_C011
    #define USES_C011   // Generic HTTP Advanced
  #endif
  #ifndef USES_C012
    #define USES_C012   // Blynk HTTP
  #endif
  #ifndef USES_C014
  #ifdef ESP32
    #define USES_C014   // homie 3 & 4dev MQTT
  #endif
  #endif
  #ifndef USES_C015
    //#define USES_C015   // Blynk
  #endif
  #ifndef USES_C017
  #ifdef ESP32
    #define USES_C017   // Zabbix
  #endif
  #endif
  #ifdef ESP32
    #ifndef USES_C018
      #define USES_C018 // TTN RN2483
    #endif
    #ifndef USES_C023
      #define USES_C023 // AT-command LoRaWAN
    #endif
  #endif
  #ifndef USES_C019
    // #define USES_C019   // ESPEasy-NOW
  #endif
#endif // ifdef CONTROLLER_SET_COLLECTION


#ifdef NOTIFIER_SET_COLLECTION
  // To be defined
#endif

// Disable few plugin(s) to make the build fit :/
#ifdef PLUGIN_BUILD_IR_EXTENDED_NO_RX
  #ifdef USES_P038
    #undef USES_P038   // NeoPixel
  #endif
  #ifdef USES_P039
    #undef USES_P039  // Environment - Thermocouple
  #endif
  #ifdef USES_P040
    #undef USES_P040  // RFID - ID12LA/RDM6300
  #endif
  #ifdef USES_P042
    #undef USES_P042   // Candle
  #endif
  #ifdef USES_P043
    #undef USES_P043   // ClkOutput
  #endif
  #ifdef USES_P079
    #undef USES_P079   // Wemos Motoshield
  #endif
  #ifdef USES_P073
    #undef USES_P073   // 7DGT
  #endif
#endif // ifdef PLUGIN_BUILD_IR_EXTENDED_NO_RX

// EXPERIMENTAL (playground) #######################
#ifdef PLUGIN_SET_EXPERIMENTAL
    #define USES_P046   // VentusW266
    #define USES_P050   // TCS34725 RGB Color Sensor with IR filter and White LED
    #define USES_P064   // APDS9960 Gesture
    #define USES_P077	// CSE7766   Was P134 on Playground


    // [copied from Playground as of 6 March 2018]
    // It needs some cleanup as some are ALSO in the main repo,
    // thus they should have been removed from the Playground repo
    // #define USES_P100	// Was SRF01, now Pulse Counter - DS2423
	// #define USES_P101	// Was NeoClock, now Wake On Lan
	#define USES_P102	// Nodo
	#define USES_P103	// Event
	#define USES_P104	// SRF02
	#define USES_P105	// RGBW
	#define USES_P106	// IRTX
	#define USES_P107	// Email_Demo
	#define USES_P108	// WOL
	#define USES_P109	// RESOL_DeltaSol_Pro
	   #define USES_P110	// P1WifiGateway      (MERGED?)
	#define USES_P111	// RF
	   //#define USES_P111	// SenseAir     (MERGED?)
	#define USES_P112	// Power
	//#define USES_P112	// RFTX
	#define USES_P113	// SI1145
	#define USES_P114	// DSM501
	//#define USES_P115	// HeatpumpIR - P088 in the main repo.
//	#define USES_P116	// ID12
	#define USES_P117	// LW12FC
	//#define USES_P117	// Neopixels
	//#define USES_P117	// Nextion
	#define USES_P118	// CCS811
	#define USES_P119	// BME680
	#define USES_P120	// Thermocouple
	#define USES_P121	// Candle
//        #define USES_P122	// SHT2x
//	      #define USES_P123	// NeoPixel_Clock  (MERGED?)
	#define USES_P124	// NeoPixelBusFX
	//#define USES_P124	// Ventus_W266_RFM69
	#define USES_P125	// ArduCAM
	#define USES_P127	// Teleinfo
	#define USES_P130	// VEML6075
	#define USES_P131	// SHT3X
	#define USES_P133	// VL53L0X
	#define USES_P141	// LedStrip
	#define USES_P142	// RGB-Strip
	#define USES_P143	// AnyonePresent
	#define USES_P144	// RC-Switch-TX
	#define USES_P145	// Itho - P118 in the main repo.
	#define USES_P149	// MHZ19
	#define USES_P150	// SDM120C
	#define USES_P153	// MAX44009
	#define USES_P162	// MPL3115A2
	#define USES_P163	// DS1631
	#define USES_P165	// SerSwitch
	#define USES_P166	// WiFiMan
	#define USES_P167	// ADS1015
	#define USES_P170	// HLW8012
	#define USES_P171	// PZEM-004T
	#define USES_P180	// Mux
	#define USES_P181	// TempHumidity_SHT2x
	#define USES_P182	// MT681
	#define USES_P199	// RF443_KaKu
	#define USES_P202	// ADC_ACcurrentSensor
	   #define USES_P205	// FrameOLED      (MERGED?)
	#define USES_P209	// IFTTTMaker
	   #define USES_P210	// MQTTImport     (MERGED?)
	#define USES_P211	// MPU6050
	#define USES_P212	// MY9291
	#define USES_P213	// VEML6070
#endif


#ifdef CONTROLLER_SET_EXPERIMENTAL
  //#define USES_C016   // Cache controller
  //#define USES_C018   // TTN/RN2483
#endif


#ifdef NOTIFIER_SET_EXPERIMENTAL
#endif


// Maximized build definition for an ESP(32) with 16MB Flash and 4MB sketch partition
// Add all plugins, controllers and features that don't fit in the COLLECTION set
#ifdef PLUGIN_SET_MAX
  // Features
  #ifndef USES_ESPEASY_NOW
//    #define USES_ESPEASY_NOW
  #endif
  #ifndef FEATURE_MDNS
    #define FEATURE_MDNS 1
  #endif

  #ifndef FEATURE_SERVO
    #define FEATURE_SERVO 1
  #endif
  #ifndef FEATURE_RTTTL
    #define FEATURE_RTTTL 1
  #endif
  #ifndef FEATURE_SETTINGS_ARCHIVE
    #define FEATURE_SETTINGS_ARCHIVE  1
  #endif
  #ifndef FEATURE_SD
    #define FEATURE_SD 1
  #endif
  #ifndef SHOW_SYSINFO_JSON
    #define SHOW_SYSINFO_JSON 1
  #endif
  #ifndef FEATURE_I2C_DEVICE_SCAN
    #define FEATURE_I2C_DEVICE_SCAN   1
  #endif
  #ifndef FEATURE_MQTT_TLS
    #define FEATURE_MQTT_TLS 1
  #endif
  #ifndef FEATURE_MQTT_DISCOVER
    #define FEATURE_MQTT_DISCOVER 1
  #endif
  #ifndef FEATURE_EMAIL_TLS
    #define FEATURE_EMAIL_TLS 1
  #endif
  #ifndef FEATURE_HTTP_TLS
    #define FEATURE_HTTP_TLS 1
  #endif

  #ifdef BUILD_NO_DEBUG
    #undef BUILD_NO_DEBUG
  #endif

  // Plugins
  #ifndef USES_P016
    #define USES_P016   // IR TSOP4838
  #endif
  #ifndef USES_P035
    #define USES_P035   // IRTX
  #endif
  #ifndef USES_P041
    #define USES_P041   // NeoClock
  #endif
  #ifndef USES_P042
    #define USES_P042   // Candle
  #endif
  #ifndef USES_P046
    #define USES_P046  // VentusW266
  #endif
  #ifndef USES_P038
    #define USES_P038   // NeoPixel
  #endif
  #ifndef USES_P041
    #define USES_P041   // NeoClock
  #endif
  #ifndef USES_P042
    #define USES_P042   // Candle
  #endif
  #ifndef USES_P057
    #define USES_P057   // HT16K33_LED
  #endif
  #ifndef USES_P070
    #define USES_P070   // NeoPixel_Clock
  #endif
  #ifndef USES_P075
    #define USES_P075   // Nextion
  #endif
  #ifndef USES_P087
    #define USES_P087   // Serial Proxy
  #endif
  #ifndef USES_P088
    #define USES_P088   // ToniA IR plugin
  #endif
  #ifndef USES_P089
    #define USES_P089   // Ping
  #endif
  #ifndef USES_P094
    #define USES_P094  // CUL Reader
  #endif
  #ifndef USES_P095
    #define USES_P095  // TFT ILI9341
  #endif
  #ifndef USES_P096
    #define USES_P096  // eInk   (Needs lib_deps = Adafruit GFX Library, LOLIN_EPD )
  #endif
  #ifndef USES_P097
    #define USES_P097   // Touch ESP32
  #endif
  #ifndef USES_P098
    #define USES_P098   // PWM motor
  #endif
  #ifndef USES_P099
    #define USES_P099   // XPT2046 Touchscreen
  #endif
  #ifndef USES_P100
    #define USES_P100   // DS2423
  #endif
  #ifndef USES_P101
    #define USES_P101   // Wake on Lan
  #endif
  #ifndef USES_P102
    #define USES_P102   // PZEM004Tv3
  #endif
  #ifndef USES_P103
    #define USES_P103   // Atlas Scientific EZO Sensors (pH, ORP, EZO, DO)
  #endif
  #ifndef USES_P104
    #define USES_P104   // MAX7219 Dot matrix display
  #endif
  #ifndef USES_P105
    #define USES_P105   // AHT10/20/21
  #endif
  #ifndef USES_P106
    #define USES_P106   // BME68x
  #endif
  #ifndef USES_P107
    #define USES_P107   // SI1145
  #endif
  #ifndef USES_P108
    #define USES_P108   // DDS238-x ZN MODBUS energy meter (was P224 in the Playground)
  #endif
  #ifndef USES_P109
    #define USES_P109   // ThermOLED
  #endif
  #ifndef USES_P110
    #define USES_P110   // VL53L0X
  #endif
  #ifndef USES_P111
    #define USES_P111   // RC522 RFID reader
  #endif
  #ifndef USES_P112
    #define USES_P112   // AS7256x
  #endif
  #ifndef USES_P113
    #define USES_P113   // VL53L1X
  #endif
  #ifndef USES_P114
    #define USES_P114   // VEML6075 UVA/UVB sensor
  #endif
  #ifndef USES_P115
    #define USES_P115   // Fuel gauge MAX1704x
  #endif
  #ifndef USES_P116
    #define USES_P116   // ST77xx
  #endif
  #ifndef USES_P117
    #define USES_P117   // SCD30
  #endif
  #ifndef USES_P118
    #define USES_P118   // Itho ventilation coontrol
  #endif
  #ifndef USES_P119
    #define USES_P119   // ITG3205 Gyro
  #endif
  #ifndef USES_P120
    #define USES_P120   // ADXL345 I2C Acceleration / Gravity
  #endif
  #ifndef USES_P121
    #define USES_P121   // HMC5883L
  #endif
  #ifndef USES_P122
    #define USES_P122   // SHT2x
  #endif
  #ifndef USES_P123
    #define USES_P123   // I2C Touchscreens
  #endif
  #ifndef USES_P124
    #define USES_P124   // I2C Multi relay
  #endif
  #ifndef USES_P125
    #define USES_P125   // ADXL345 SPI Acceleration / Gravity
  #endif
  #ifndef USES_P126
    #define USES_P126   // 74HC595 Shift register
  #endif
  #ifndef USES_P127
    #define USES_P127   // CDM7160
  #endif
  #ifndef USES_P128
    #define USES_P128   // NeoPixelBusFX
  #endif
  #ifndef USES_P129
    #define USES_P129   // 74HC165 Input shiftregisters
  #endif
  #ifndef USES_P130
//    #define USES_P130   //
  #endif
  #ifndef USES_P131
    #define USES_P131   // NeoMatrix
  #endif
  #ifndef USES_P132
    #define USES_P132   // INA3221
  #endif
  #ifndef USES_P133
    #define USES_P133   // LTR390
  #endif
  #ifndef USES_P134
    #define USES_P134   // A02YYUW
  #endif
  #ifndef USES_P135
    #define USES_P135   // SCD4x
  #endif
  #ifndef USES_P136
//    #define USES_P136   // OLED w. AdafruitGFX_Helper
  #endif
  #ifndef USES_P137
    #define USES_P137   // AXP192
  #endif
  #ifndef USES_P138
    #define USES_P138   // IP5306
  #endif
  #ifndef USES_P139
    #define USES_P139   // AXP2101
  #endif
  #ifndef USES_P140
    #define USES_P140   // CardKB
  #endif
  #ifndef USES_P141
    #define USES_P141   // PCD8544 Nokia 5110
  #endif
  #ifndef USES_P142
    #define USES_P142   // Position - AS5600
  #endif
  #ifndef USES_P143
    #define USES_P143   // I2C Rotary encoders
  #endif
  #ifndef USES_P144
    #define USES_P144   // Dust - PM1006(K) (Vindriktning)
  #endif
  #ifndef USES_P145
    #define USES_P145   // gasses MQxxx (MQ135, MQ3, etc)
  #endif
  #ifndef USES_P146
    #define USES_P146   // Cache Controller Reader
  #endif
  #ifndef USES_P147
    #define USES_P147   // Gases - SGP4x CO2
  #endif
  #ifndef USES_P148
    #define USES_P148   // POWR3xxD/THR3xxD
  #endif
  #ifndef USES_P149
    // #define USES_P149   //ePaper 1.9" 91 segments
  #endif
  #ifndef USES_P150
    #define USES_P150   // TMP117 Temperature
  #endif
  #ifndef USES_P151
    #define USES_P151   // Environment - I2C Honeywell Pressure
  #endif
  #if defined(SOC_DAC_SUPPORTED) && SOC_DAC_SUPPORTED // Only supported on ESP32 and ESP32-S2
    #define USES_P152   // ESP32 DAC
  #endif
  #ifndef USES_P153
    #define USES_P153   // Environment - SHT4x
  #endif
  #ifndef USES_P154
    #define USES_P154   // Environment - BMP3xx I2C
  #endif
  #ifndef USES_P157
    #define USES_P157   // Display - HT16K33 14 segment
  #endif
  #ifndef USES_P172
    #define USES_P172   // Environment - BMP3xx SPI
  #endif
  #ifndef USES_P159
    #define USES_P159   // Presence - LD2410 Radar detection
  #endif
  #ifndef USES_P162
    #define USES_P162   // Output - MCP42xxx Digipot
  #endif
  #ifndef USES_P165
    #define USES_P165   // Display - NeoPixel (7-Segment)
  #endif
  #ifndef USES_P163
    #define USES_P163   // Environment - RadSens I2C radiation counter
  #endif
  #ifndef USES_P166
    #define USES_P166   // Output - GP8403 DAC 0-10V
  #endif
  #ifndef USES_P167
    #define USES_P167   // Environment - IKEA Vindstyrka SEN54 temperature , humidity and air quality
  #endif
  #ifndef USES_P168
    #define USES_P168   // Light - VEML6030/VEML7700
  #endif
  #ifndef USES_P169
    #define USES_P169   // Environment - AS3935 Lightning Detector
  #endif

  #ifndef USES_P170
    #define USES_P170   // Input - I2C Liquid level sensor
  #endif
  #ifndef USES_P173
    #define USES_P173   // Environment - SHTC3
  #endif
  #ifndef USES_P176
    #define USES_P176   // Communication - Victron VE.Direct
  #endif
  #ifndef USES_P175
    #define USES_P175   // Dust - PMSx003i I2C
  #endif
  #ifndef USES_P177
    #define USES_P177   // Environment - I2C XDB401 pressure
  #endif
  #ifndef USES_P178
    #define USES_P178   // Extra IO - LU9685 Servo controller
  #endif

  #ifndef USES_P180
    #define USES_P180   // Generic - I2C Generic
  #endif

  #ifndef USES_P192
    #define USES_P192   // Switch input - MCP23S17 (SPI)
  #endif

  // Controllers
  #ifndef USES_C015
    #define USES_C015   // Blynk
  #endif
  #ifndef USES_C016
    #define USES_C016   // Cache controller
  #endif
  #ifndef USES_C018
    #define USES_C018 // TTN RN2483
  #endif
  #ifndef USES_C023
    #define USES_C023 // AT-command LoRaWAN
  #endif


  // Notifiers

#endif // PLUGIN_SET_MAX


/******************************************************************************\
 * Remove incompatible plugins ************************************************
\******************************************************************************/
#ifdef ESP32
//  #undef USES_P010   // BH1750          (doesn't work yet on ESP32)
//  #undef USES_P049   // MHZ19           (doesn't work yet on ESP32)

//  #undef USES_P052   // SenseAir        (doesn't work yet on ESP32)
//  #undef USES_P053   // PMSx003

//  #undef USES_P056   // SDS011-Dust     (doesn't work yet on ESP32)
//  #undef USES_P065   // DRF0299
//  #undef USES_P071   // Kamstrup401
//  #undef USES_P075   // Nextion
//  #undef USES_P078   // Eastron Modbus Energy meters (doesn't work yet on ESP32)
//  #undef USES_P082   // GPS
#endif


#ifdef ARDUINO_ESP8266_RELEASE_2_3_0
  #ifdef USES_P081
    #undef USES_P081   // Cron
  #endif


#endif

#if !defined(USES_P140) && defined(ESP32) && !defined(UN_USES_P140) // Enabled for all ESP32, so we need a way to un-use
  #define USES_P140
#endif
#if defined(UN_USES_P140) && defined(USES_P140)
  #undef USES_P140
#endif

/******************************************************************************\
 * Libraries dependencies *****************************************************
\******************************************************************************/
#if defined(USES_P044) && !defined(USES_P020) // P020 is used to replace/emulate P044
  #define USES_P020
#endif
#if defined(USES_P020) || defined(USES_P049) || defined(USES_P052) || defined(USES_P053) || defined(USES_P056)  || defined(USES_P065) || defined(USES_P071) || defined(USES_P075) || defined(USES_P077) || defined(USES_P078) || defined(USES_P082) || defined(USES_P085) || defined(USES_P087) || defined(USES_P093)|| defined(USES_P094) || defined(USES_P102) || defined(USES_P108) || defined(USES_P134) || defined(USES_P144) || defined(USES_P159) || defined(USES_P176) || defined(USES_C018)
  // At least one plugin uses serial.
  #ifndef PLUGIN_USES_SERIAL
    #define PLUGIN_USES_SERIAL
  #endif
#else
  // No plugin uses serial, so make sure software serial is not included.
  #define DISABLE_SOFTWARE_SERIAL
#endif

#if defined(USES_P095) || defined(USES_P096) || defined(USES_P116) || defined(USES_P131) || defined(USES_P141) || defined(USES_P123) || defined(USES_P165) // Add any plugin that uses AdafruitGFX_Helper
  #ifndef PLUGIN_USES_ADAFRUITGFX
    #define PLUGIN_USES_ADAFRUITGFX // Ensure AdafruitGFX_helper is available for graphics displays (only)
  #endif
#endif

#if defined(USES_P099) || defined(USES_P123)
  #ifndef PLUGIN_USES_TOUCHHANDLER
    #define PLUGIN_USES_TOUCHHANDLER
  #endif
#endif

/*
#if defined(USES_P00x) || defined(USES_P00y)
#include <the_required_lib.h>
#endif
*/

#ifdef USES_C013
  #ifdef FEATURE_ESPEASY_P2P
    #undef FEATURE_ESPEASY_P2P
  #endif
  #define FEATURE_ESPEASY_P2P 1
#endif

#if defined(USES_C018) || defined(USES_C023)
  #ifdef FEATURE_PACKED_RAW_DATA
    #undef FEATURE_PACKED_RAW_DATA
  #endif
  #define FEATURE_PACKED_RAW_DATA 1
#endif

#if defined(USES_C019)
  #ifndef USES_ESPEASY_NOW
    #define USES_ESPEASY_NOW
  #endif
#endif

#if defined(USES_P085) || defined (USES_P052) || defined(USES_P078) || defined(USES_P108)
  // FIXME TD-er: Is this correct? Those plugins use Modbus_RTU.
  #ifdef FEATURE_MODBUS
    #undef FEATURE_MODBUS
  #endif
  #define FEATURE_MODBUS  1
#endif

#if defined(USES_C001) || defined (USES_C002) || defined(USES_P029)
  #ifndef FEATURE_DOMOTICZ
    #define FEATURE_DOMOTICZ  1
  #endif
#endif

#if FEATURE_DOMOTICZ  // Move Domoticz enabling logic together
    #if !defined(USES_C001) && !FEATURE_NO_HTTP_CLIENT
      #define USES_C001   // Domoticz HTTP
    #endif
    #ifndef USES_C002
      #define USES_C002   // Domoticz MQTT
    #endif
    #ifndef USES_P029
      #define USES_P029   // Output
    #endif
#endif

#if FEATURE_NO_HTTP_CLIENT  // Disable HTTP features
  // Disable HTTP related Controllers/features
  #ifdef FEATURE_SEND_TO_HTTP
    #undef FEATURE_SEND_TO_HTTP
  #endif
  #define FEATURE_SEND_TO_HTTP  0 // Disabled
  #ifdef FEATURE_POST_TO_HTTP
    #undef FEATURE_POST_TO_HTTP
  #endif
  #define FEATURE_POST_TO_HTTP  0 // Disabled
  #ifdef FEATURE_PUT_TO_HTTP
    #undef FEATURE_PUT_TO_HTTP
  #endif
  #define FEATURE_PUT_TO_HTTP  0 // Disabled
#endif


// Disable Homie plugin for now in the dev build to make it fit.
#if (defined(PLUGIN_DISPLAY_A_COLLECTION) || defined(PLUGIN_DISPLAY_B_COLLECTION)) && defined(USES_C014) && defined(ESP8266)
  #undef USES_C014
#endif

// VCC builds need a bit more, disable timing stats to make it fit.
#ifndef PLUGIN_BUILD_CUSTOM
  #if FEATURE_ADC_VCC && !(defined(PLUGIN_SET_MAX) || defined(NO_LIMIT_BUILD_SIZE))
    #ifndef LIMIT_BUILD_SIZE
      #define LIMIT_BUILD_SIZE
    #endif
    #ifndef NOTIFIER_SET_NONE
      #define NOTIFIER_SET_NONE
    #endif

  #endif
  #ifdef ESP8266_1M
    #ifndef LIMIT_BUILD_SIZE
      #define LIMIT_BUILD_SIZE
    #endif
    #ifndef NOTIFIER_SET_NONE
      #define NOTIFIER_SET_NONE
    #endif
    #ifndef DISABLE_SC16IS752_Serial
      #define DISABLE_SC16IS752_Serial
    #endif
  #endif
#endif


// Due to size restrictions, disable a few plugins/controllers for 1M builds
#ifdef ESP8266_1M
  #ifdef USES_C003
    #undef USES_C003
  #endif
  #ifdef USES_C016
    #undef USES_C016  // Cache controller
  #endif
  #ifdef FEATURE_SD
    #undef FEATURE_SD  // Unlikely on 1M units
  #endif
  #define FEATURE_SD 0
  #define NO_GLOBAL_SD
  #ifndef LIMIT_BUILD_SIZE
    #define LIMIT_BUILD_SIZE
  #endif
  #ifdef FEATURE_EXT_RTC
    #undef FEATURE_EXT_RTC
  #endif
  #define FEATURE_EXT_RTC 0
  #ifdef FEATURE_EXT_RTC_PCF8583
    #undef FEATURE_EXT_RTC_PCF8583
  #endif
  #define FEATURE_EXT_RTC_PCF8583 0
  #ifndef BUILD_NO_DEBUG
    #define BUILD_NO_DEBUG
  #endif
  #ifndef PLUGIN_NEOPIXEL_COLLECTION
    #ifdef USES_P041  // Disable NeoPixel specials
      #undef USES_P041
    #endif
    #ifdef USES_P042
      #undef USES_P042
    #endif
    #ifdef USES_P043
      #undef USES_P043
    #endif
  #endif
#endif

#if defined(PLUGIN_BUILD_MAX_ESP32) || defined(NO_LIMIT_BUILD_SIZE)
  #ifdef LIMIT_BUILD_SIZE
    #undef LIMIT_BUILD_SIZE
  #endif
  #ifdef BUILD_NO_DEBUG
    #undef BUILD_NO_DEBUG
  #endif
#endif

// Disable some diagnostic parts to make builds fit.
#ifdef LIMIT_BUILD_SIZE
  #ifdef WEBSERVER_TIMINGSTATS
    #undef WEBSERVER_TIMINGSTATS
  #endif

  // Do not include large blobs but fetch them from CDN
  #ifndef WEBSERVER_USE_CDN_JS_CSS
    #define WEBSERVER_USE_CDN_JS_CSS
  #endif
  #ifdef WEBSERVER_CSS
      #undef WEBSERVER_CSS
  #endif
  #ifndef WEBSERVER_EMBED_CUSTOM_CSS
    #ifdef EMBED_ESPEASY_DEFAULT_MIN_CSS
      #undef EMBED_ESPEASY_DEFAULT_MIN_CSS
    #endif
  #endif
  #ifdef WEBSERVER_INCLUDE_JS
      #undef WEBSERVER_INCLUDE_JS
  #endif
  #ifdef EMBED_ESPEASY_DEFAULT_MIN_CSS
    #undef EMBED_ESPEASY_DEFAULT_MIN_CSS
  #endif

  #ifdef WEBSERVER_GITHUB_COPY
    #undef WEBSERVER_GITHUB_COPY
  #endif
  #ifdef WEBSERVER_CUSTOM
    // TD-er: Removing WEBSERVER_CUSTOM does free up another 1.7k
//    #undef WEBSERVER_CUSTOM
  #endif


  #ifndef BUILD_NO_DEBUG
    #define BUILD_NO_DEBUG
  #endif
  #ifndef BUILD_NO_SPECIAL_CHARACTERS_STRINGCONVERTER
    #define BUILD_NO_SPECIAL_CHARACTERS_STRINGCONVERTER
  #endif
  #ifndef KEEP_I2C_MULTIPLEXER
    #ifdef FEATURE_I2CMULTIPLEXER
      #undef FEATURE_I2CMULTIPLEXER
    #endif
    #define FEATURE_I2CMULTIPLEXER  0
  #endif
  #ifdef FEATURE_SETTINGS_ARCHIVE
    #undef FEATURE_SETTINGS_ARCHIVE
  #endif
  #define FEATURE_SETTINGS_ARCHIVE  0

  #ifndef PLUGIN_BUILD_CUSTOM
  // #ifdef FEATURE_SERVO
  //   #undef FEATURE_SERVO
  // #endif
  // #define FEATURE_SERVO 0
  #endif
  #ifdef FEATURE_RTTTL
    #undef FEATURE_RTTTL
  #endif
  #define FEATURE_RTTTL 0
  #ifdef FEATURE_TOOLTIPS
    #undef FEATURE_TOOLTIPS
  #endif
  #define FEATURE_TOOLTIPS  0
  #ifdef FEATURE_BLYNK
    #undef FEATURE_BLYNK
  #endif
  #define FEATURE_BLYNK 0
  #if !defined(PLUGIN_SET_COLLECTION) && !defined(PLUGIN_SET_SONOFF_POW)
    #ifdef USES_P076
      #undef USES_P076   // HLW8012   in POW r1
    #endif
    #ifdef USES_P093
      #undef USES_P093   // Mitsubishi Heat Pump
    #endif
    #ifdef USES_P100 // Pulse Counter - DS2423
      #undef USES_P100
    #endif
    #ifdef USES_C017 // Zabbix
      #undef USES_C017
    #endif
  #endif
  #ifdef USES_C012
    #undef USES_C012 // Blynk
  #endif
  #ifdef USES_C015
    #undef USES_C015 // Blynk
  #endif
  #ifdef USES_C016
    #undef USES_C016 // Cache controller
  #endif
  #ifdef USES_C018
    #undef USES_C018 // LoRa TTN - RN2483/RN2903
  #endif
  #ifdef USES_C023
    #undef USES_C023 // AT-command LoRaWAN
  #endif

  #if defined(FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES) && !defined(KEEP_TRIGONOMETRIC_FUNCTIONS_RULES)
    #undef FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES
  #endif
  #ifndef KEEP_TRIGONOMETRIC_FUNCTIONS_RULES
    #define FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 0
  #endif
  #ifdef FEATURE_SSDP
    #undef FEATURE_SSDP
  #endif
  #define FEATURE_SSDP  0
  #ifdef FEATURE_PLUGIN_STATS
    #undef FEATURE_PLUGIN_STATS
  #endif
  #define FEATURE_PLUGIN_STATS  0
  #ifdef FEATURE_CHART_JS
    #undef FEATURE_CHART_JS
  #endif
  #define FEATURE_CHART_JS  0
  #ifdef FEATURE_RULES_EASY_COLOR_CODE
    #undef FEATURE_RULES_EASY_COLOR_CODE
  #endif
  #define FEATURE_RULES_EASY_COLOR_CODE 0
  #if FEATURE_EXT_RTC
    #undef FEATURE_EXT_RTC
    #define FEATURE_EXT_RTC 0
  #endif

  #ifdef FEATURE_DNS_SERVER
    #undef FEATURE_DNS_SERVER
  #endif
  #define FEATURE_DNS_SERVER 0

  #ifdef FEATURE_MDNS
    #undef FEATURE_MDNS
  #endif
  #define FEATURE_MDNS 0

  #ifdef FEATURE_ARDUINO_OTA
    #undef FEATURE_ARDUINO_OTA
  #endif
  #define FEATURE_ARDUINO_OTA 0
#endif

// Timing stats page needs timing stats
#if defined(WEBSERVER_TIMINGSTATS) && !FEATURE_TIMING_STATS
  #undef FEATURE_TIMING_STATS
  #define FEATURE_TIMING_STATS  1
#endif

// If timing stats page is not included, there is no need in collecting the stats
#if !defined(WEBSERVER_TIMINGSTATS) && FEATURE_TIMING_STATS
  #undef FEATURE_TIMING_STATS
  #define FEATURE_TIMING_STATS  0
#endif


#ifdef BUILD_NO_DEBUG
  #ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
    #define BUILD_NO_DIAGNOSTIC_COMMANDS
  #endif
  #ifndef BUILD_NO_RAM_TRACKER
    #define BUILD_NO_RAM_TRACKER
  #endif
#endif

  // Do not include large blobs but fetch them from CDN
#ifdef WEBSERVER_USE_CDN_JS_CSS
  #ifdef WEBSERVER_FAVICON
    #ifndef WEBSERVER_FAVICON_CDN
      #define WEBSERVER_FAVICON_CDN
    #endif
  #endif
  #ifdef WEBSERVER_CSS
    #undef WEBSERVER_CSS
  #endif
  #ifdef WEBSERVER_INCLUDE_JS
    #undef WEBSERVER_INCLUDE_JS
  #endif
  #ifdef EMBED_ESPEASY_DEFAULT_MIN_CSS
    #undef EMBED_ESPEASY_DEFAULT_MIN_CSS
  #endif
#endif

#if defined(USES_C002) || defined (USES_C005) || defined(USES_C006) || defined(USES_C014) || defined(USES_P037)
  #ifdef FEATURE_MQTT
    #undef FEATURE_MQTT
  #endif
  #define FEATURE_MQTT  1
#endif

#if defined(USES_C012) || defined (USES_C015)
  #ifdef FEATURE_BLYNK
    #undef FEATURE_BLYNK
  #endif
  #define FEATURE_BLYNK 1
#endif

// Specific notifier plugins may be enabled via Custom.h, regardless
// whether NOTIFIER_SET_NONE is defined
#if defined(USES_N001) || defined(USES_N002)
  #ifndef FEATURE_NOTIFIER
    #define FEATURE_NOTIFIER  1
  #endif
#endif

// Cache Controller Reader plugin needs Cache Controller
#if defined(USES_P146) && !defined(USES_C016)
  #define USES_C016
#endif

#if defined(USES_P146) || defined(USES_C016)
  #ifdef FEATURE_RTC_CACHE_STORAGE
    #undef FEATURE_RTC_CACHE_STORAGE
  #endif
  #define FEATURE_RTC_CACHE_STORAGE 1
#endif



// P098 PWM motor needs P003 pulse
#if defined(USES_P098)
  #ifndef USES_P003
    #define USES_P003
  #endif
#endif

// P175 Dust PMSA003i needs P053 Dust PMSx003_S
#if defined(USES_P175)
  #ifndef USES_P053
    #define USES_P053
  #endif
#endif

#if FEATURE_MQTT
// MQTT_MAX_PACKET_SIZE : Maximum packet size
#ifndef MQTT_MAX_PACKET_SIZE
  #define MQTT_MAX_PACKET_SIZE 1024 // Is also used in PubSubClient
#endif
#endif //if FEATURE_MQTT


// It may have gotten undefined to fit a build. Make sure the Blynk controllers are not defined
#if !FEATURE_BLYNK
  #ifdef USES_C012
    #undef USES_C012
  #endif
  #ifdef USES_C015
    #undef USES_C015
  #endif
#endif

#if FEATURE_ARDUINO_OTA
  #ifndef LIMIT_BUILD_SIZE
    #ifndef FEATURE_MDNS
      // TD-er: 2026/04/06  Still as stable as a drunk man on roller skates, better not use it
      #ifdef ESP32
        #if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 4)
          // See if it is now more usable...
          // See: 
          // https://github.com/letscontrolit/ESPEasy/issues/5061
          // https://github.com/letscontrolit/ESPEasy/issues/5513#issuecomment-4143114757
          #define FEATURE_MDNS  0
        #else
          #define FEATURE_MDNS  0
        #endif
      #else
        // Do not use MDNS on ESP8266 due to memory leak
        #define FEATURE_MDNS  0
      #endif
    #endif
  #endif
#endif

#if FEATURE_MDNS
  #ifndef FEATURE_DNS_SERVER
    #define FEATURE_DNS_SERVER  1
  #endif
#endif

#ifdef WEBSERVER_SETUP
  #ifndef PLUGIN_BUILD_MINIMAL_OTA
    #ifndef FEATURE_DNS_SERVER
      #define FEATURE_DNS_SERVER  1
    #endif
  #endif
#endif

#if FEATURE_SETTINGS_ARCHIVE || FEATURE_CUSTOM_PROVISIONING
  #ifndef FEATURE_DOWNLOAD
    #define FEATURE_DOWNLOAD  1
  #endif
#endif

// Here we can re-enable specific features in the COLLECTION sets as we have created some space there by splitting them up
#if defined(COLLECTION_FEATURE_RTTTL) && (defined(PLUGIN_SET_COLLECTION_A) || defined(PLUGIN_SET_COLLECTION_B) || defined(PLUGIN_SET_COLLECTION_C) || defined(PLUGIN_SET_COLLECTION_D) || defined(PLUGIN_SET_COLLECTION_E) || defined(PLUGIN_SET_COLLECTION_F) || defined(PLUGIN_SET_COLLECTION_G) || defined(PLUGIN_SET_COLLECTION_H))
  #ifndef FEATURE_RTTTL
    #define FEATURE_RTTTL 1
  #endif
#endif

#ifndef FEATURE_MQTT_TLS
  #if defined(ESP32) && ESP_IDF_VERSION_MAJOR >= 5 && FEATURE_MQTT
    #define FEATURE_MQTT_TLS 1
  #else
    #define FEATURE_MQTT_TLS 0
  #endif
#endif

#ifndef FEATURE_EMAIL_TLS
  #if defined(ESP32) && ESP_IDF_VERSION_MAJOR >= 5 && defined(USES_N001)
    #define FEATURE_EMAIL_TLS 1
  #else
    #define FEATURE_EMAIL_TLS 0
  #endif
#endif

#ifdef ESP8266
// It just doesn't work on ESP8266, too slow, too high memory requirements
//#if defined(LIMIT_BUILD_SIZE) || defined(ESP8266_1M)
  #if FEATURE_MQTT_TLS
    #undef FEATURE_MQTT_TLS
    #define FEATURE_MQTT_TLS 0
  #endif
  #if FEATURE_EMAIL_TLS
    #undef FEATURE_EMAIL_TLS
    #define FEATURE_EMAIL_TLS 0
  #endif
  #if FEATURE_HTTP_TLS
    #undef FEATURE_HTTP_TLS
    #define FEATURE_HTTP_TLS 0
  #endif
#endif


#if !defined(FEATURE_MQTT_DISCOVER) && FEATURE_MQTT
  #if defined(LIMIT_BUILD_SIZE) || defined(ESP8266) // Must enable this explicitly for ESP8266 Custom build
    #define FEATURE_MQTT_DISCOVER 0
  #else
    #define FEATURE_MQTT_DISCOVER 1
  #endif
#endif
#if !defined(FEATURE_MQTT_DEVICECLASS) && FEATURE_MQTT
  #if defined(LIMIT_BUILD_SIZE) || defined(ESP8266) // Must enable this explicitly for ESP8266 Custom build
    #define FEATURE_MQTT_DEVICECLASS 0
  #else
    #define FEATURE_MQTT_DEVICECLASS 1
  #endif
#endif
#if !FEATURE_MQTT_DISCOVER && FEATURE_MQTT_DEVICECLASS
  #undef FEATURE_MQTT_DEVICECLASS
  #define FEATURE_MQTT_DEVICECLASS 0
#endif

#if !defined(FEATURE_MQTT_STATE_CLASS) && FEATURE_MQTT
  #if defined(LIMIT_BUILD_SIZE) || defined(ESP8266) // Must enable this explicitly for ESP8266 Custom build
    #define FEATURE_MQTT_STATE_CLASS 0
  #else
    #define FEATURE_MQTT_STATE_CLASS 1
  #endif
#endif
#if !FEATURE_MQTT_DISCOVER && FEATURE_MQTT_STATE_CLASS
  #undef FEATURE_MQTT_STATE_CLASS
  #define FEATURE_MQTT_STATE_CLASS 0
#endif

#ifndef FEATURE_CUSTOM_TASKVAR_VTYPE
  #if defined(LIMIT_BUILD_SIZE) || defined(ESP8266) // Must enable this explicitly for ESP8266 Custom build
    #define FEATURE_CUSTOM_TASKVAR_VTYPE 0
  #else
    #define FEATURE_CUSTOM_TASKVAR_VTYPE 1
  #endif
#endif // ifndef FEATURE_CUSTOM_TASKVAR_VTYPE

#ifdef USES_ESPEASY_NOW
  #if defined(LIMIT_BUILD_SIZE) || defined(ESP8266_1M) || (defined(ESP8266) && defined(PLUGIN_BUILD_IR))
    // Will not fit on ESP8266 along with IR plugins included
    #undef USES_ESPEASY_NOW
  #endif
#endif

#if defined(USES_C019) && !defined(USES_ESPEASY_NOW)
  // C019 depends on ESPEASY_NOW, so don't use it if ESPEasy_NOW is excluded
  #undef USES_C019
#endif

#if defined(USES_C019) && !defined(FEATURE_PACKED_RAW_DATA)
  #define FEATURE_PACKED_RAW_DATA  1
#endif


// By default we enable the SHOW_SYSINFO_JSON when we enable the WEBSERVER_NEW_UI
#ifdef WEBSERVER_NEW_UI
  #define SHOW_SYSINFO_JSON 1
#endif

#ifdef USES_ESPEASY_NOW
  // ESPEasy-NOW needs the P2P feature
  #ifdef FEATURE_ESPEASY_P2P
    #undef FEATURE_ESPEASY_P2P
  #endif
  #define FEATURE_ESPEASY_P2P 1
#endif

#if !defined(ESP32) && defined(USES_P148)
  // This chip/display is only used on ESP32 devices made by Sonoff
  #undef USES_P148   // Sonoff POWR3xxD and THR3xxD display
#endif

#ifndef FEATURE_ZEROFILLED_UNITNUMBER
  #ifdef ESP8266_1M
    #define FEATURE_ZEROFILLED_UNITNUMBER    0
  #else
    #define FEATURE_ZEROFILLED_UNITNUMBER    1
  #endif
#endif



// Make sure all features which have not been set exclusively will be disabled.
// This should be done at the end of this file.
// Keep them alfabetically sorted so it is easier to add new ones

#ifndef FEATURE_BLYNK
#define FEATURE_BLYNK                         0
#endif

#ifndef FEATURE_CHART_JS
#define FEATURE_CHART_JS                      0
#endif

#ifndef FEATURE_RULES_EASY_COLOR_CODE
#define FEATURE_RULES_EASY_COLOR_CODE         0
#endif


#ifndef FEATURE_CUSTOM_PROVISIONING
#define FEATURE_CUSTOM_PROVISIONING           0
#endif

#ifndef FEATURE_RTC_CACHE_STORAGE
#define FEATURE_RTC_CACHE_STORAGE             0
#endif

#ifndef FEATURE_DNS_SERVER                    
#define FEATURE_DNS_SERVER                    0
#endif

#ifndef FEATURE_DOMOTICZ
#define FEATURE_DOMOTICZ                      0
#endif

#ifndef FEATURE_DOWNLOAD
#define FEATURE_DOWNLOAD                      0
#endif

#ifndef FEATURE_ESPEASY_P2P
#define FEATURE_ESPEASY_P2P                   0
#endif

#ifndef FEATURE_ETHERNET
#define FEATURE_ETHERNET                      0
#endif

#ifndef FEATURE_PPP_MODEM
#ifdef ESP32
#ifdef ESP32_4M
// For now we need to keep build size in mind
#define FEATURE_PPP_MODEM                     0
#else
#if CONFIG_LWIP_PPP_SUPPORT
#define FEATURE_PPP_MODEM                     1
#else
#define FEATURE_PPP_MODEM                     0
#endif
#endif
#else
#define FEATURE_PPP_MODEM                     0
#endif
#endif

#if FEATURE_PPP_MODEM && defined __has_include && !__has_include("esp_modem_c_api_types.h")
#undef FEATURE_PPP_MODEM
#define FEATURE_PPP_MODEM 0
#endif


#ifndef FEATURE_WIFI
#ifdef ESP8266
#define FEATURE_WIFI                          1
#elif SOC_WIFI_SUPPORTED || CONFIG_ESP_WIFI_REMOTE_ENABLED
#define FEATURE_WIFI                          1
#else
#define FEATURE_WIFI                          0
#endif
#endif

#ifndef FEATURE_EXT_RTC
#define FEATURE_EXT_RTC                       0
#endif

#ifndef FEATURE_FHEM
#define FEATURE_FHEM                          0
#endif

#ifndef FEATURE_GPIO_USE_ESP8266_WAVEFORM
 #ifdef ESP8266
  #define FEATURE_GPIO_USE_ESP8266_WAVEFORM   1
 #else
  #define FEATURE_GPIO_USE_ESP8266_WAVEFORM   0
 #endif
#endif

#ifndef FEATURE_HOMEASSISTANT_OPENHAB         
#define FEATURE_HOMEASSISTANT_OPENHAB         0
#endif

#ifndef FEATURE_I2CMULTIPLEXER
#define FEATURE_I2CMULTIPLEXER                0
#endif

#ifndef FEATURE_I2C_DEVICE_SCAN
  #ifdef ESP32
    #define FEATURE_I2C_DEVICE_SCAN           1
  #else
    #define FEATURE_I2C_DEVICE_SCAN           0
  #endif
#endif

#ifndef FEATURE_MDNS
#define FEATURE_MDNS                          0
#endif

#ifndef FEATURE_MODBUS
#define FEATURE_MODBUS                        0
#endif

#ifndef FEATURE_MODBUS_INTERFACES_TAB // TODO Temporary, until P183 finished
#ifdef USES_P183
#define FEATURE_MODBUS_INTERFACES_TAB         1
#else
#define FEATURE_MODBUS_INTERFACES_TAB         0
#endif
#endif

#ifndef FEATURE_CAN
#define FEATURE_CAN                           0
#endif // ifndef FEATURE_CAN

#ifndef FEATURE_WRMBUS // mBus (wired)
#define FEATURE_WRMBUS                        0
#endif // ifndef FEATURE_WRMBUS

#ifndef FEATURE_WIMBUS // w-mBus (wireless)
#define FEATURE_WIMBUS                        0
#endif // ifndef FEATURE_WIMBUS

#ifndef FEATURE_MQTT
#define FEATURE_MQTT                          0
#endif

#ifndef FEATURE_NON_STANDARD_24_TASKS
#define FEATURE_NON_STANDARD_24_TASKS         0
#endif

#ifndef FEATURE_NOTIFIER
#define FEATURE_NOTIFIER                      0
#endif

#ifndef FEATURE_PACKED_RAW_DATA
#define FEATURE_PACKED_RAW_DATA               0
#endif

#ifndef FEATURE_PLUGIN_STATS
#define FEATURE_PLUGIN_STATS                  0
#endif

#if FEATURE_NETWORK_STATS && !FEATURE_PLUGIN_STATS
// FEATURE_NETWORK_STATS requires FEATURE_PLUGIN_STATS
#undef FEATURE_NETWORK_STATS
#endif


#ifndef FEATURE_NETWORK_STATS
#if defined(ESP32) && !defined(LIMIT_BUILD_SIZE) && defined(FEATURE_CHART_JS) && FEATURE_CHART_JS && defined(FEATURE_PLUGIN_STATS) && FEATURE_PLUGIN_STATS
#define FEATURE_NETWORK_STATS                 1
#else
#define FEATURE_NETWORK_STATS                 0
#endif
#endif

#ifndef FEATURE_NETWORK_TRAFFIC_COUNT
#if FEATURE_NETWORK_STATS
#define FEATURE_NETWORK_TRAFFIC_COUNT         1
#else
#define FEATURE_NETWORK_TRAFFIC_COUNT         0
#endif
#endif


#ifndef FEATURE_REPORTING
#define FEATURE_REPORTING                     0
#endif

#ifndef FEATURE_RTTTL
#define FEATURE_RTTTL                         0
#endif
#if defined(FEATURE_RTTTL) && !FEATURE_RTTTL && defined(KEEP_RTTTL)
  #undef FEATURE_RTTTL
  #define FEATURE_RTTTL 1
#endif
#if FEATURE_RTTTL && !defined(FEATURE_ANYRTTTL_LIB)
  #define FEATURE_ANYRTTTL_LIB 1    // Enable AnyRtttl library
#endif
#ifndef FEATURE_ANYRTTTL_LIB
  #define FEATURE_ANYRTTTL_LIB 0
#endif
#ifndef FEATURE_ANYRTTTL_ASYNC
  #define FEATURE_ANYRTTTL_ASYNC 1 // Use Async by default for better (non-blocking) behavior
#endif
#if FEATURE_ANYRTTTL_ASYNC && !defined(FEATURE_RTTTL_EVENTS)
  #define FEATURE_RTTTL_EVENTS   1 // Enable RTTTL events for Async use, for blocking it doesn't make sense
#endif

#ifndef FEATURE_SD
#define FEATURE_SD                            0
#endif

#ifndef FEATURE_SERVO
#define FEATURE_SERVO                         1
#endif

#ifndef FEATURE_SETTINGS_ARCHIVE              
#ifdef ESP32
#define FEATURE_SETTINGS_ARCHIVE              1
#else
#define FEATURE_SETTINGS_ARCHIVE              0
#endif
#endif


#if FEATURE_SETTINGS_ARCHIVE
#if defined(FEATURE_DOWNLOAD) && !FEATURE_DOWNLOAD
#undef FEATURE_DOWNLOAD
#endif
#ifndef FEATURE_DOWNLOAD
#define FEATURE_DOWNLOAD 1
#endif
#endif

#ifndef FEATURE_SSDP
#define FEATURE_SSDP                          0
#endif

#ifndef FEATURE_TIMING_STATS
#define FEATURE_TIMING_STATS                  0
#endif

#ifndef FEATURE_TOOLTIPS
#define FEATURE_TOOLTIPS                      0
#endif

#ifndef FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES
#define FEATURE_TRIGONOMETRIC_FUNCTIONS_RULES 0
#endif


#ifndef SHOW_SYSINFO_JSON
#define SHOW_SYSINFO_JSON 0
#endif


#ifndef FEATURE_SEND_TO_HTTP
  #define FEATURE_SEND_TO_HTTP  1 // Enabled by default
#endif

#ifndef FEATURE_POST_TO_HTTP
  #define FEATURE_POST_TO_HTTP  1 // Enabled by default
#endif

#ifndef FEATURE_PUT_TO_HTTP
  #define FEATURE_PUT_TO_HTTP   1 // Enabled by default
#endif

#ifndef FEATURE_HTTP_CLIENT
  #define FEATURE_HTTP_CLIENT   0 // Disable by default
#endif

#ifndef FEATURE_PLUGIN_PRIORITY
  #define FEATURE_PLUGIN_PRIORITY   0 // Disable by default
#endif

#ifndef FEATURE_INTERNAL_TEMPERATURE
  #if defined(ESP32) // Feature is only available on (most?) ESP32 chips
    #define FEATURE_INTERNAL_TEMPERATURE 1
  #else
    #define FEATURE_INTERNAL_TEMPERATURE 0 // Not evailable on ESP8266
  #endif
#endif
#if defined(FEATURE_INTERNAL_TEMPERATURE) && defined(ESP8266)
  #undef FEATURE_INTERNAL_TEMPERATURE
  #define FEATURE_INTERNAL_TEMPERATURE   0 // Not evailable on ESP8266
#endif

#ifndef FEATURE_I2C_DEVICE_CHECK
  #ifdef ESP8266_1M
    #define FEATURE_I2C_DEVICE_CHECK  0 // Disabled by default for 1M units
  #else
    #define FEATURE_I2C_DEVICE_CHECK  1 // Enabled by default
  #endif
#endif

#ifndef FEATURE_I2C_GET_ADDRESS
  #ifdef ESP8266_1M
    #define FEATURE_I2C_GET_ADDRESS   0 // Disabled by default for 1M units
  #else
    #define FEATURE_I2C_GET_ADDRESS   1 // Enabled by default
  #endif
#endif

#if FEATURE_I2C_DEVICE_CHECK && !FEATURE_I2C_GET_ADDRESS
  #undef FEATURE_I2C_GET_ADDRESS
  #define FEATURE_I2C_GET_ADDRESS     1 // Needed by FEATURE_I2C_DEVICE_CHECK
#endif

#if !FEATURE_HTTP_CLIENT && (defined(USES_C001) || defined(USES_C008) || defined(USES_C009) || defined(USES_C011) || (defined(FEATURE_SEND_TO_HTTP) && FEATURE_SEND_TO_HTTP) || (defined(FEATURE_POST_TO_HTTP) && FEATURE_POST_TO_HTTP) || (defined(FEATURE_PUT_TO_HTTP) && FEATURE_PUT_TO_HTTP) || (defined(FEATURE_DOWNLOAD) && FEATURE_DOWNLOAD) || (defined(FEATURE_SETTINGS_ARCHIVE) && FEATURE_SETTINGS_ARCHIVE))
  #undef FEATURE_HTTP_CLIENT
  #define FEATURE_HTTP_CLIENT   1 // Enable because required for these controllers/features
#endif

#ifndef FEATURE_HTTP_TLS
  #if defined(ESP32) && (FEATURE_SEND_TO_HTTP || FEATURE_POST_TO_HTTP || FEATURE_PUT_TO_HTTP)
    #define FEATURE_HTTP_TLS 1
  #else
    #define FEATURE_HTTP_TLS 0
  #endif
#endif // ifndef FEATURE_HTTP_TLS

#if FEATURE_MQTT_TLS || FEATURE_EMAIL_TLS || FEATURE_HTTP_TLS
  #if defined(FEATURE_TLS) && !FEATURE_TLS
    #undef FEATURE_TLS
  #endif
  #ifndef FEATURE_TLS
    #define FEATURE_TLS 1
  #endif
#endif


#ifndef FEATURE_AUTO_DARK_MODE
  #ifdef LIMIT_BUILD_SIZE
    #define FEATURE_AUTO_DARK_MODE            0
  #else
    #define FEATURE_AUTO_DARK_MODE            1
  #endif
#endif

#ifndef DISABLE_SC16IS752_SPI
  #define DISABLE_SC16IS752_SPI
#endif

#ifndef FEATURE_PINSTATE_EXTENDED
  #ifdef ESP8266_1M
    #define FEATURE_PINSTATE_EXTENDED           0 // Don't use extended pinstate feature on 1M builds
  #else
    #define FEATURE_PINSTATE_EXTENDED           1 // Enable by default for all other builds
  #endif
#endif

#ifndef FEATURE_DEFINE_SERIAL_CONSOLE_PORT
  #if defined(ESP8266_1M) || defined(LIMIT_BUILD_SIZE)
    #define FEATURE_DEFINE_SERIAL_CONSOLE_PORT 0
  #else
    #define FEATURE_DEFINE_SERIAL_CONSOLE_PORT 1
  #endif
#endif

#if FEATURE_DEFINE_SERIAL_CONSOLE_PORT
# if USES_HWCDC || USES_USBCDC
#  define USES_ESPEASY_CONSOLE_FALLBACK_PORT 1
# endif // if USES_HWCDC || USES_USBCDC
# ifndef PLUGIN_USES_SERIAL
// Needs Plugin_Helper_serial
#  define PLUGIN_USES_SERIAL
# endif
#endif // if FEATURE_DEFINE_SERIAL_CONSOLE_PORT


#ifndef USES_ESPEASY_CONSOLE_FALLBACK_PORT
# define USES_ESPEASY_CONSOLE_FALLBACK_PORT 0
#endif // ifndef USES_ESPEASY_CONSOLE_FALLBACK_PORT


#if !FEATURE_PLUGIN_PRIORITY && (defined(USES_P137) || defined(USES_P139))
  #undef FEATURE_PLUGIN_PRIORITY
  #define FEATURE_PLUGIN_PRIORITY   1
#endif

// Enable FEATURE_ADC_VCC to measure supply voltage using the analog pin
// Please note that the TOUT pin has to be disconnected in this mode
// Use the "System Info" device to read the VCC value
#ifndef FEATURE_ADC_VCC
  #define FEATURE_ADC_VCC                  0
#endif

// Extra task value types, typically used in Dummy tasks.
// For example 32-bit, 64-bit ints and doubles.
#ifndef FEATURE_EXTENDED_TASK_VALUE_TYPES
  #ifdef ESP8266_1M
    #define FEATURE_EXTENDED_TASK_VALUE_TYPES  0
  #else
    #define FEATURE_EXTENDED_TASK_VALUE_TYPES  1
  #endif
#endif

#ifndef FEATURE_SET_WIFI_TX_PWR
  # ifndef SOC_WIFI_SUPPORTED
    #define FEATURE_SET_WIFI_TX_PWR   0
  #else
    #ifdef ESP32
      #if defined(ESP32S2) || defined(ESP32S3) || defined(ESP32C2) || defined(ESP32C3) || defined(ESP32C5) || defined(ESP32C6)
        #define FEATURE_SET_WIFI_TX_PWR   1
      #else
        // TD-er: Disable setting TX power on ESP32 as it seems to cause issues on IDF4.4
        #define FEATURE_SET_WIFI_TX_PWR   1
      #endif
    #elif defined(ESP8266)
      #ifndef LIMIT_BUILD_SIZE
        #define FEATURE_SET_WIFI_TX_PWR   1
      #else
        #define FEATURE_SET_WIFI_TX_PWR   0
      #endif
    #endif
  #endif
#endif


#ifndef FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
  #if defined(ESP8266)// && defined(LIMIT_BUILD_SIZE)
    #define FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE 0
  #else
    #define FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE 1
  #endif
#endif

// ESPEASY_RULES_FLOAT_TYPE should be either double (default) or float.
// It is solely based on FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
// This can save about 9+ kByte in build size to use only float types
#ifdef ESPEASY_RULES_FLOAT_TYPE
  #undef ESPEASY_RULES_FLOAT_TYPE
#endif
#if FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
  #define ESPEASY_RULES_FLOAT_TYPE double
#else
  #define ESPEASY_RULES_FLOAT_TYPE float
#endif

#ifndef ESPEASY_SERIAL_0
#if defined(ESP32) && !defined(NO_GLOBAL_INSTANCES) && !defined(NO_GLOBAL_SERIAL) && ARDUINO_USB_CDC_ON_BOOT // Serial used for USB CDC
  #define ESPEASY_SERIAL_0 Serial0
#else
  #define ESPEASY_SERIAL_0 Serial
#endif
#endif


#if FEATURE_MDNS
  #ifdef ESP32S2
    #undef FEATURE_MDNS
    #define FEATURE_MDNS 0
  #endif
#endif

#ifndef FEATURE_IMPROV
  #if defined(ESP8266) && defined(LIMIT_BUILD_SIZE)
    #define FEATURE_IMPROV 0
  #else
    #define FEATURE_IMPROV 1
  #endif
#endif

#ifndef FEATURE_CHART_STORAGE_LAYOUT
  #if defined(LIMIT_BUILD_SIZE) || defined(BUILD_MINIMAL_OTA) || defined(BUILD_NO_DEBUG)
    #define FEATURE_CHART_STORAGE_LAYOUT 0
  #else
    #define FEATURE_CHART_STORAGE_LAYOUT 1
  #endif
#endif

#ifndef FEATURE_TARSTREAM_SUPPORT
  #ifdef LIMIT_BUILD_SIZE
    #define FEATURE_TARSTREAM_SUPPORT   0
  #else
    #define FEATURE_TARSTREAM_SUPPORT   1
  #endif
#endif // FEATURE_TARSTREAM_SUPPORT

// Check for plugins that will use Extended Custom Settings storage when available
#ifndef FEATURE_EXTENDED_CUSTOM_SETTINGS
  #if defined(USES_P094) || defined(USES_P095) || defined(USES_P096) || defined(USES_P099) || defined(USES_P104) || defined(USES_P116) || defined(USES_P123) || defined(USES_P131) || defined(USES_P180)
    #define FEATURE_EXTENDED_CUSTOM_SETTINGS 1
  #else
    #define FEATURE_EXTENDED_CUSTOM_SETTINGS 0
  #endif
#endif // ifndef FEATURE_EXTENDED_CUSTOM_SETTINGS

    

#ifndef FEATURE_CLEAR_I2C_STUCK
  #ifdef ESP8266
  #ifdef ESP8266_1M
    // Typically 1M builds do not use any I2C
    #define FEATURE_CLEAR_I2C_STUCK 0
  #else
    #define FEATURE_CLEAR_I2C_STUCK 1
  #endif
  #endif
  #ifdef ESP32
    #if ESP_IDF_VERSION_MAJOR >= 5
      // Messing with the I2C pin mode doesn't work well on IDF5.x
      #define FEATURE_CLEAR_I2C_STUCK 0
    #else
      #define FEATURE_CLEAR_I2C_STUCK 1
    #endif
  #endif
#endif


#ifdef USES_P036 // Framed OLED
// Double buffer allows to check for changed pixels and thus send less data to the display
# ifndef OLEDDISPLAY_DOUBLE_BUFFER
#  if defined(ESP32) || defined(USE_SECOND_HEAP)
#   define OLEDDISPLAY_DOUBLE_BUFFER
#  endif
# endif
#endif

// Incompatible plugins with ESP32-C2 // (C6 seems to work as intended)
#if defined(ESP32C2) // || defined(ESP32C6)
 #define DISABLE_NEOPIXEL_PLUGINS 1
#endif

#ifndef FEATURE_USE_IPV6
# if ESP_IDF_VERSION_MAJOR>=5 && defined(LWIP_IPV6)// && !defined(ESP32C2)
#  define FEATURE_USE_IPV6   1
# else 
#  define FEATURE_USE_IPV6   0
# endif
#endif

// Make sure CONFIG_ETH_USE_ESP32_EMAC is defined on older SDK versions.
#if FEATURE_ETHERNET && ESP_IDF_VERSION_MAJOR<5
#ifndef CONFIG_ETH_USE_ESP32_EMAC
#ifdef ESP32_CLASSIC
#define CONFIG_ETH_USE_ESP32_EMAC 1
#endif
#endif
#endif

#if defined(DISABLE_NEOPIXEL_PLUGINS) && DISABLE_NEOPIXEL_PLUGINS
  // Disable NeoPixel plugins
  #ifdef USES_P038
  #undef USES_P038
  #endif
  #ifdef USES_P041
  #undef USES_P041
  #endif
  #ifdef USES_P042
  #undef USES_P042
  #endif
  #ifdef USES_P070
  #undef USES_P070
  #endif
  #ifdef USES_P128
  #undef USES_P128
  #endif
  #ifdef USES_P131
  #undef USES_P131
  #endif
  #ifdef USES_P165
    #undef USES_P165
  #endif
#endif


#ifndef FEATURE_BUSCMD_STRING
# if defined(LIMIT_BUILD_SIZE) || defined(ESP8266)
#  define FEATURE_BUSCMD_STRING   0
# else // if defined(LIMIT_BUILD_SIZE) || defined(ESP8266)
#  define FEATURE_BUSCMD_STRING   1
# endif // if defined(LIMIT_BUILD_SIZE) || defined(ESP8266)
#endif // ifndef FEATURE_BUSCMD_STRING


#ifndef FEATURE_STRING_VARIABLES
  #ifdef ESP32
    #define FEATURE_STRING_VARIABLES  1
  #endif
  #ifdef ESP8266
    #define FEATURE_STRING_VARIABLES  0
  #endif
#endif // ifndef FEATURE_STRING_VARIABLES
#if FEATURE_STRING_VARIABLES && defined(ESP8266) // NOT supported on ESP8266 because of limited available memory
  #undef FEATURE_STRING_VARIABLES
  #define FEATURE_STRING_VARIABLES  0
#endif
  
  
#if !defined(CUSTOM_BUILD_CDN_URL) && !defined(FEATURE_ALTERNATIVE_CDN_URL)
  #ifdef ESP32
    // Allow to set alternative CDN URL as the default one may not be accessible from all countries
    #define FEATURE_ALTERNATIVE_CDN_URL 1
  #else
  #if defined(WEBSERVER_EMBED_CUSTOM_CSS) || defined(EMBED_ESPEASY_DEFAULT_MIN_CSS) || defined(EMBED_ESPEASY_DEFAULT_MIN_CSS_USE_GZ)
    #define FEATURE_ALTERNATIVE_CDN_URL 0 // No need to configure custom CDN url when all content is included in build
  #else
    #define FEATURE_ALTERNATIVE_CDN_URL 1
  #endif
  #endif
#endif // if !defined(CUSTOM_BUILD_CDN_URL)
#if defined(FEATURE_ALTERNATIVE_CDN_URL) && FEATURE_ALTERNATIVE_CDN_URL && defined(PLUGIN_BUILD_MINIMAL_OTA)
  #undef FEATURE_ALTERNATIVE_CDN_URL
  #define FEATURE_ALTERNATIVE_CDN_URL 0
#endif


// Enable dependencies for custom provisioning
// FIXME TD-er: What about using this feature on non-Custom builds????
#if FEATURE_CUSTOM_PROVISIONING 
  #ifdef FEATURE_DOWNLOAD
    #undef FEATURE_DOWNLOAD
  #endif
  #define FEATURE_DOWNLOAD 1
  #ifdef FEATURE_SETTINGS_ARCHIVE
    #undef FEATURE_SETTINGS_ARCHIVE
  #endif
  #define FEATURE_SETTINGS_ARCHIVE 1
#endif


#if defined(USES_P004) || defined(USES_P080) || defined(USES_P100)
  #define FEATURE_DALLAS_HELPER   1
#endif
#ifndef FEATURE_DALLAS_HELPER
  #define FEATURE_DALLAS_HELPER   0 // Only when Dallas/Maxim 1-wire plugins are included
#endif
#if FEATURE_DALLAS_HELPER && !defined(FEATURE_COMMAND_OWSCAN)
  #ifdef MINIMAL_OTA
    #define FEATURE_COMMAND_OWSCAN  0 // Exclude owscan command for minimal-OTA builds
  #else // ifdef MINIMAL_OTA
    #define FEATURE_COMMAND_OWSCAN  1
  #endif // ifdef MINIMAL_OTA
#endif
#ifndef FEATURE_COMMAND_OWSCAN
  #define FEATURE_COMMAND_OWSCAN  0 // Remaining cases: disable command
#endif // ifndef FEATURE_COMMAND_OWSCAN

// TODO TD-er: Test feature, must remove
/*
#ifdef FEATURE_ALTERNATIVE_CDN_URL
#undef FEATURE_ALTERNATIVE_CDN_URL
#endif
#define FEATURE_ALTERNATIVE_CDN_URL 1
*/

#ifndef FEATURE_I2C_MULTIPLE
  #ifdef ESP8266
    #define FEATURE_I2C_MULTIPLE  0 // NOT SUPPORTED
  #endif 
  #ifdef ESP32
    #define FEATURE_I2C_MULTIPLE  1
  #endif 
#endif
#if FEATURE_I2C_MULTIPLE
  #ifndef FEATURE_I2C_INTERFACE_3
    #define FEATURE_I2C_INTERFACE_3 0 // Not enabled by default
  #endif
#endif
#if defined(ESP8266) && FEATURE_I2C_MULTIPLE
  #undef FEATURE_I2C_MULTIPLE
  #define FEATURE_I2C_MULTIPLE    0 // NOT SUPPORTED
#endif

#ifndef FEATURE_TASKVALUE_UNIT_OF_MEASURE
  #ifdef ESP32
    #define FEATURE_TASKVALUE_UNIT_OF_MEASURE   1
  #endif
  #ifdef ESP8266
    #define FEATURE_TASKVALUE_UNIT_OF_MEASURE   0 // Disabled by default on ESP8266
  #endif
#endif

#ifndef FEATURE_TASKVALUE_ATTRIBUTES
  #ifdef ESP32
    #define FEATURE_TASKVALUE_ATTRIBUTES  1
  #endif
  #ifdef ESP8266
    #define FEATURE_TASKVALUE_ATTRIBUTES  0 // Disabled by default on ESP8266
  #endif
#endif // if FEATURE_TASKVALUE_ATTRIBUTES

#ifndef FEATURE_EEPROM_EXTERNAL
  #ifdef ESP32
    #define FEATURE_EEPROM_EXTERNAL  1
  #endif
  #ifdef ESP8266
    #ifdef LIMIT_BUILD_SIZE
      #define FEATURE_EEPROM_EXTERNAL  0 // Disabled for limited builds on ESP8266
    #else
      #define FEATURE_EEPROM_EXTERNAL  0 // Disabled by default on ESP8266
    #endif
  #endif
#endif // ifndef FEATURE_EEPROM_EXTERNAL

#if FEATURE_EXT_RTC
#ifndef FEATURE_RTC_SRAM_STORAGE
  #ifdef ESP32
    #define FEATURE_RTC_SRAM_STORAGE      1
  #endif
  #ifdef ESP8266
    #ifdef LIMIT_BUILD_SIZE
      #define FEATURE_RTC_SRAM_STORAGE    0 // Disabled for limited builds on ESP8266
    #else
      #define FEATURE_RTC_SRAM_STORAGE    0 // Disabled by default on ESP8266
    #endif
  #endif
#endif // ifndef FEATURE_RTC_SRAM_STORAGE
#ifndef FEATURE_EXT_RTC_PCF8583
  #if defined(PLUGIN_BUILD_MAX_ESP32)
    #define FEATURE_EXT_RTC_PCF8583       1 // Also include PCF8583, that has 240 bytes of SRAM
  #else // if defined(PLUGIN_BUILD_MAX_ESP32)
    #define FEATURE_EXT_RTC_PCF8583       0 // Also include PCF8583, that has 240 bytes of SRAM
  #endif // if defined(PLUGIN_BUILD_MAX_ESP32)
#endif
#else // if FEATURE_EXT_RTC
  #define FEATURE_RTC_SRAM_STORAGE      0  // Not available
#endif // if FEATURE_EXT_RTC
#if FEATURE_RTC_SRAM_STORAGE
  #define FEATURE_SRAM_STORAGE_DOUBLE   1 // 1 = double-size SRAM storage = 8 bytes per slot
#else // if FEATURE_RTC_SRAM_STORAGE
  #define FEATURE_SRAM_STORAGE_DOUBLE   0 // 0 = float-size SRAM storage = 4 bytes per slot
#endif // if FEATURE_RTC_SRAM_STORAGE

#ifndef FEATURE_PLUGIN_LIST
  #ifdef ESP32
    #define FEATURE_PLUGIN_LIST           1
  #endif
  #ifdef ESP8266
    #define FEATURE_PLUGIN_LIST           0 // Disabled by default on ESP8266
  #endif
#endif // ifndef FEATURE_PLUGIN_LIST

#ifndef FEATURE_MQTT_CONNECT_BACKGROUND
  #ifdef ESP32
    #define FEATURE_MQTT_CONNECT_BACKGROUND   1
  #endif
  #ifdef ESP8266
    #define FEATURE_MQTT_CONNECT_BACKGROUND   0 // Disabled explicitly on ESP8266
  #endif
#endif // if FEATURE_MQTT_CONNECT_BACKGROUND
#if defined(ESP8266) && FEATURE_MQTT_CONNECT_BACKGROUND
  #undef FEATURE_MQTT_CONNECT_BACKGROUND
  #define FEATURE_MQTT_CONNECT_BACKGROUND     0 // Disable always on ESP8266
#endif // if defined(ESP8266) && FEATURE_MQTT_CONNECT_BACKGROUND

#ifndef FEATURE_LAT_LONG_VAR_CMD
  #ifdef ESP32
    #define FEATURE_LAT_LONG_VAR_CMD    1
  #endif
  #ifdef ESP8266
    #define FEATURE_LAT_LONG_VAR_CMD    0
  #endif
#endif // ifndef FEATURE_LAT_LONG_VAR_CMD

//-------------------HTTPResponseParser Section----------------
#ifndef FEATURE_THINGSPEAK_EVENT
  #if defined(PLUGIN_BUILD_MAX_ESP32)
    #define FEATURE_THINGSPEAK_EVENT 1
  #else
    #define FEATURE_THINGSPEAK_EVENT 0
  #endif
#endif

#ifndef FEATURE_OPENMETEO_EVENT
  #if defined(PLUGIN_BUILD_MAX_ESP32)
    #define FEATURE_OPENMETEO_EVENT 1
  #else
    #define FEATURE_OPENMETEO_EVENT 0
  #endif
#endif

#ifndef FEATURE_JSON_EVENT
  #if defined(PLUGIN_BUILD_MAX_ESP32)
    #define FEATURE_JSON_EVENT 1
  #else
    #define FEATURE_JSON_EVENT 0
  #endif
#endif

#if FEATURE_THINGSPEAK_EVENT || FEATURE_OPENMETEO_EVENT || FEATURE_JSON_EVENT
  #define RESPONSE_PARSER_SUPPORT 1
#else
  #define RESPONSE_PARSER_SUPPORT 0
#endif
//-------------------End of HTTPResponseParser Section----------

#ifndef FEATURE_JSON_PARSE
  #if defined(ESP32) && (defined(USES_P037) || FEATURE_JSON_EVENT) // and other JSON-parsing features
    #define FEATURE_JSON_PARSE    1 // By default only on ESP32
  #else
    #define FEATURE_JSON_PARSE    0
  #endif // if defined(USES_P037) || FEATURE_JSON_EVENT
#endif // ifndef FEATURE_JSON_PARSE

#ifndef FEATURE_EXTENDED_STRING_FUNCTIONS
  #ifdef ESP32
    #define FEATURE_EXTENDED_STRING_FUNCTIONS   1
  #endif // ifdef ESP32
  #ifdef ESP8266
    #define FEATURE_EXTENDED_STRING_FUNCTIONS   0
  #endif // ifdef ESP8266
#endif // ifndef FEATURE_EXTENDED_STRING_FUNCTIONS
#if defined(ESP8266) && FEATURE_JSON_PARSE && !FEATURE_EXTENDED_STRING_FUNCTIONS
  #undef FEATURE_JSON_PARSE
  #define FEATURE_JSON_PARSE  0
#endif // if FEATURE_JSON_PARSE && !FEATURE_EXTENDED_STRING_FUNCTIONS

  #if !(defined(SOC_DAC_SUPPORTED) && SOC_DAC_SUPPORTED)
    #ifdef USES_P152
      #undef USES_P152
    #endif
  #endif

  #if !(defined(SOC_TOUCH_SENSOR_SUPPORTED) && SOC_TOUCH_SENSOR_SUPPORTED)
    #ifdef USES_P097
      #undef USES_P097
    #endif
  #endif

#if FEATURE_PPP_MODEM && !defined(ESP32)
#undef FEATURE_PPP_MODEM
#define FEATURE_PPP_MODEM  0
#endif

#if FEATURE_WIFI
  #ifndef USES_NW001
    #define USES_NW001
  #endif 
  #ifndef USES_NW002
    #define USES_NW002
  #endif
#else
  #ifdef USES_NW001
    #undef USES_NW001
  #endif
  #ifdef USES_NW002
    #undef USES_NW002
  #endif
#endif
#if FEATURE_ETHERNET && CONFIG_ETH_USE_ESP32_EMAC
  #ifndef USES_NW003
    #define USES_NW003
  #endif
#else
  #ifdef USES_NW003
    #undef USES_NW003
  #endif
#endif

#if FEATURE_ETHERNET && CONFIG_ETH_USE_SPI_ETHERNET
  #ifndef USES_NW004
    #define USES_NW004
  #endif
#else
  #ifdef USES_NW004
    #undef USES_NW004
  #endif
#endif



#if FEATURE_PPP_MODEM
  #ifndef USES_NW005
    #define USES_NW005
  #endif
#else
  #ifdef USES_NW005
    #undef USES_NW005
  #endif
#endif

#ifndef FEATURE_SYSLOG
#define FEATURE_SYSLOG 1
#endif

#if !defined(SOC_WIFI_SUPPORTED) && defined(ESP32)
#define FEATURE_OTA_FW_UPDATE_ESP_HOSTED_MCU   1
#else 
#define FEATURE_OTA_FW_UPDATE_ESP_HOSTED_MCU   0
#endif


#if defined(USES_NW003) || defined(USES_NW004) || defined(USES_NW005)
# ifndef FEATURE_STORE_NETWORK_INTERFACE_SETTINGS
#  define FEATURE_STORE_NETWORK_INTERFACE_SETTINGS  1
# endif
#else
# ifdef FEATURE_STORE_NETWORK_INTERFACE_SETTINGS
#  undef FEATURE_STORE_NETWORK_INTERFACE_SETTINGS
# endif
# define FEATURE_STORE_NETWORK_INTERFACE_SETTINGS  0
#endif

#ifndef FEATURE_STORE_CREDENTIALS_SEPARATE_FILE
# ifdef ESP32
#  define FEATURE_STORE_CREDENTIALS_SEPARATE_FILE 1
# endif
# ifdef ESP8266
#  define FEATURE_STORE_CREDENTIALS_SEPARATE_FILE 0
# endif
#endif

#if FEATURE_STORE_CREDENTIALS_SEPARATE_FILE || FEATURE_STORE_NETWORK_INTERFACE_SETTINGS
# ifdef FEATURE_ESPEASY_KEY_VALUE_STORE
#  undef FEATURE_ESPEASY_KEY_VALUE_STORE
# endif
# define FEATURE_ESPEASY_KEY_VALUE_STORE 1
#endif

#if defined(USES_P192) && !defined(USES_P009)
  #define USES_P009   // P192 (MCP23S17) re-uses code from P009 (MCP23017)
#endif

#ifdef USES_P180
#ifdef FEATURE_BUS_COMMAND
#undef FEATURE_BUS_COMMAND
#endif
#ifndef FEATURE_BUS_COMMAND
#define FEATURE_BUS_COMMAND 1
#endif
#endif

#ifndef FEATURE_COLORIZE_CONSOLE_LOGS
#ifdef LIMIT_BUILD_SIZE
#define FEATURE_COLORIZE_CONSOLE_LOGS 0
#else
#define FEATURE_COLORIZE_CONSOLE_LOGS 1
#endif
#endif

#ifndef FEATURE_I2C
  #ifdef ESP32
    #define FEATURE_I2C  1
  #else
    // TODO TD-er: Add check for plugins requiring I2C
    // Checks:  
    //  FEATURE_I2CMULTIPLEXER
    //  FEATURE_PLUGIN_PRIORITY
    //  FEATURE_I2C_MULTIPLE
    //  FEATURE_CLEAR_I2C_STUCK
    //  FEATURE_I2C_GET_ADDRESS
    //  FEATURE_EXT_RTC
    //   I2C Watchdog???? Settings.WDI2CAddress
    #ifdef PLUGIN_BUILD_MINIMAL_OTA
      #ifdef USES_P180
        #define FEATURE_I2C  1
      #else
        #define FEATURE_I2C  0
      #endif
    #else
      #define FEATURE_I2C  1
    #endif
  #endif
#endif

#if !FEATURE_I2C
# ifdef WEBSERVER_I2C_SCANNER
#  undef WEBSERVER_I2C_SCANNER
# endif
#endif

#ifndef FEATURE_SPI
  #if FEATURE_SD
  #define FEATURE_SPI  1
  // TODO TD-er: Add check for plugins requiring SPI
  #else
  #if defined(USES_NW004) || defined(USES_P039) || defined(USES_P046) || defined(USES_P095) || defined(USES_P096) || defined(USES_P099) || defined(USES_P104) || defined(USES_P111) || defined(USES_P116) || defined(USES_P118) || defined(USES_P125) || defined(USES_P141) || defined(USES_P162) || defined(USES_P172) || defined(USES_P192)
  #define FEATURE_SPI  1
  #else
  #define FEATURE_SPI  0
  #endif
#endif
#endif


#if !FEATURE_SPI && !FEATURE_I2C && !FEATURE_MODBUS && !FEATURE_CAN && !FEATURE_WRMBUS && !FEATURE_WIMBUS
#ifdef WEBSERVER_INTERFACES
#undef WEBSERVER_INTERFACES
#endif
#endif // if !FEATURE_SPI && !FEATURE_I2C && !FEATURE_MODBUS && !FEATURE_CAN && !FEATURE_WRMBUS && !FEATURE_WIMBUS



#ifndef DEBUG_PCONFIG_RANGE_CHECK
// N.B. Build size increase compared to previous level, based on MAX builds 20260824
//      Size increase of level 3 depends also on path length of source files.
// 0: no range check (use for builds with already build size issues)
// 1: Basic range check, log when out of bounds (+1k)
// 2: Include line nr of file where error occured (+13k)
// 3: include filename + path of source file (+23k)
# ifndef BUILD_NO_DEBUG
#  ifdef PLUGIN_BUILD_MAX_ESP32
#   define DEBUG_PCONFIG_RANGE_CHECK 3
#  else
#   define DEBUG_PCONFIG_RANGE_CHECK 1
#  endif
# else
#  define DEBUG_PCONFIG_RANGE_CHECK 0
# endif 
#endif

#ifdef ESP32
// SSDP needs UdpContext, which isn't available for ESP32 (or I don't know what it is called there)
// TODO TD-er: See https://github.com/gitpeut/esp32SSDP/tree/master
// and https://github.com/esp8266/Arduino/issues/2283#issuecomment-299635604
    #ifdef FEATURE_SSDP
    #undef FEATURE_SSDP
    #endif
    #define FEATURE_SSDP  0
#endif


// Experimental: Don't register the destructors of global objects, as these are never called on ESP32, to reduce build size.
// See src/src/Helpers/skip_global_destructors.cpp
#ifndef FEATURE_SKIP_GLOBAL_DESTRUCTORS
  #define FEATURE_SKIP_GLOBAL_DESTRUCTORS 1
#endif

// Use a compact atof(), used by String::toFloat() and String::toDouble(), to reduce build size on ESP8266.
// See src/src/Helpers/compact_atof.cpp
#ifndef FEATURE_COMPACT_ATOF
  #ifdef ESP8266
    #define FEATURE_COMPACT_ATOF 1
  #else
    #define FEATURE_COMPACT_ATOF 0
  #endif
#endif


#endif // CUSTOMBUILD_DEFINE_PLUGIN_SETS_H
