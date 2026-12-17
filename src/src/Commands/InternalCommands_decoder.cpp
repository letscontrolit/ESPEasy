#include "../Commands/InternalCommands_decoder.h"

#include "../DataStructs/TimingStats.h"
#include "../Helpers/StringConverter.h"

// Keep the order of elements in ESPEasy_cmd_e enum
// the same as in the PROGMEM strings below
//
// The first item in the PROGMEM strings below should be an enum
// which is always included in each build as it is used to set an offset
// to compute the final enum value.
//
// Keep the offset used in match_ESPEasy_internal_command in sync
// when adding new commands


const char Internal_commands_ab[] PROGMEM =
  "accessinfo|"
  "asyncevent|"
  "build|"
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "background|"
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
#ifdef USES_C012
  "blynkget|"
#endif // #ifdef USES_C012
#ifdef USES_C015
  "blynkset|"
#endif // #ifdef USES_C015
;

#define Int_cmd_c_offset ESPEasy_cmd_e::clearaccessblock
const char Internal_commands_c[] PROGMEM =
  "clearaccessblock|"
  "clearpassword|"
  "clearrtcram|"
#ifdef ESP8266
  "clearsdkwifi|"
  "clearwifirfcal|"
#endif // #ifdef ESP8266
  "config|"
  "controllerdisable|"
  "controllerenable|"
;

#define Int_cmd_d_offset ESPEasy_cmd_e::datetime
const char Internal_commands_d[] PROGMEM =
  "datetime|"
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "debug|"
#endif
  "dec|"
  "deepsleep|"
  "delay|"
#if FEATURE_PLUGIN_PRIORITY
  "disableprioritytask|"
#endif // #if FEATURE_PLUGIN_PRIORITY
  "dns|"
  "dst|"
;

#if FEATURE_WIFI
#define Int_cmd_e_offset ESPEasy_cmd_e::erasesdkwifi
#else
#define Int_cmd_e_offset ESPEasy_cmd_e::event
#endif
const char Internal_commands_e[] PROGMEM =
#if FEATURE_WIFI
  "erasesdkwifi|"
#endif
  "event|"
  "executerules|"
#if FEATURE_ETHERNET
  "ethip|"
  "ethgateway|"
  "ethsubnet|"
  "ethdns|"
  "ethdisconnect|"
  "ethwifimode|"
#endif // FEATURE_ETHERNET
;

#define Int_cmd_fghij_offset ESPEasy_cmd_e::factoryreset
const char Internal_commands_fghij[] PROGMEM =
  "factoryreset|"
  "gateway|"
  "gpio|"
  "gpiotoggle|"
#if FEATURE_WIFI
  "hiddenssid|"
#endif
#if FEATURE_I2C
  "i2cscanner|"
#endif
  "inc|"
  "ip|"
#if FEATURE_USE_IPV6
  "ip6|"
#endif
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "jsonportstatus|"
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
;

#if FEATURE_LAT_LONG_VAR_CMD
#define Int_cmd_l_offset ESPEasy_cmd_e::latitude
#else // if FEATURE_LAT_LONG_VAR_CMD
#define Int_cmd_l_offset ESPEasy_cmd_e::let
#endif // if FEATURE_LAT_LONG_VAR_CMD
const char Internal_commands_l[] PROGMEM =
  #if FEATURE_LAT_LONG_VAR_CMD
  "latitude|"
  #endif // if FEATURE_LAT_LONG_VAR_CMD
  "let|"
  #if FEATURE_STRING_VARIABLES
  "letstr|"
  #endif
  "load|"
  "logentry|"
  #if FEATURE_LAT_LONG_VAR_CMD
  "longitude|"
  #endif // if FEATURE_LAT_LONG_VAR_CMD
  "looptimerset|"
  "looptimerset_ms|"
  "looptimersetandrun|"
  "looptimersetandrun_ms|"
  "longpulse|"
  "longpulse_ms|"
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "logportstatus|"
  "lowmem|"
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
;

#define Int_cmd_m_offset ESPEasy_cmd_e::monitor
const char Internal_commands_m[] PROGMEM =
  "monitor|"
  "monitorrange|"
#ifdef USES_P009
  "mcpgpio|"
  "mcpgpiorange|"
  "mcpgpiopattern|"
  "mcpgpiotoggle|"
  "mcplongpulse|"
  "mcplongpulse_ms|"
  "mcpmode|"
  "mcpmoderange|"
  "mcppulse|"
#endif // #ifdef USES_P009
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "malloc|"
  "meminfo|"
  "meminfodetail|"
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
;

#define Int_cmd_no_offset ESPEasy_cmd_e::name
const char Internal_commands_no[] PROGMEM =
  "name|"
  "networkdisable|"
  "networkenable|"
#if FEATURE_STORE_NETWORK_INTERFACE_SETTINGS
  "networkexportconfig|"
  "networkimportconfig|"
#endif
  "nosleep|"
#if FEATURE_NOTIFIER
  "notify|"
#endif // #if FEATURE_NOTIFIER
  "ntphost|"
#if FEATURE_DALLAS_HELPER && FEATURE_COMMAND_OWSCAN
  "owscan|"
#endif // if FEATURE_DALLAS_HELPER && FEATURE_COMMAND_OWSCAN
;

#define Int_cmd_p_offset ESPEasy_cmd_e::password
const char Internal_commands_p[] PROGMEM =
  "password|"
#ifdef USES_P019
  "pcfgpio|"
  "pcfgpiorange|"
  "pcfgpiopattern|"
  "pcfgpiotoggle|"
  "pcflongpulse|"
  "pcflongpulse_ms|"
  "pcfmode|"
  "pcfmoderange|"
  "pcfpulse|"
#endif // #ifdef USES_P019
#if FEATURE_POST_TO_HTTP
  "posttohttp|"
#if FEATURE_HTTP_TLS
  "posttohttps|"
#endif // if FEATURE_HTTP_TLS
#endif // #if FEATURE_POST_TO_HTTP
#if FEATURE_CUSTOM_PROVISIONING
  "provision|"
#endif   // #if FEATURE_CUSTOM_PROVISIONING
  "pulse|"
#if FEATURE_MQTT
  "publish|"
  "publishr|"
#endif // #if FEATURE_MQTT
#if FEATURE_PUT_TO_HTTP
  "puttohttp|"
#if FEATURE_HTTP_TLS
  "puttohttps|"
#endif // if FEATURE_HTTP_TLS
#endif // #if FEATURE_PUT_TO_HTTP
  "pwm|"
;

#define Int_cmd_r_offset ESPEasy_cmd_e::reboot
const char Internal_commands_r[] PROGMEM =
  "reboot|"
  "resetflashwritecounter|"
  "restart|"
  "rtttl|"
  "rules|"
;

#define Int_cmd_s_offset ESPEasy_cmd_e::save
const char Internal_commands_s[] PROGMEM =
  "save|"
  "scheduletaskrun|"
#if FEATURE_SD
  "sdcard|"
  "sdremove|"
#endif // #if FEATURE_SD
#if FEATURE_ESPEASY_P2P
  "sendto|"
#endif // #if FEATURE_ESPEASY_P2P
#if FEATURE_SEND_TO_HTTP
  "sendtohttp|"
#if FEATURE_HTTP_TLS
  "sendtohttps|"
#endif // if FEATURE_HTTP_TLS
#endif // FEATURE_SEND_TO_HTTP
  "sendtoudp|"
  "sendtoudpmix|"
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "serialfloat|"
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "settings|"
#if FEATURE_SERVO
  "servo|"
#endif // #if FEATURE_SERVO
  "status|"
  "subnet|"
#if FEATURE_MQTT
  "subscribe|"
#endif // #if FEATURE_MQTT
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
  "sysload|"
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS
;

#define Int_cmd_t_offset ESPEasy_cmd_e::taskclear
const char Internal_commands_t[] PROGMEM =
  "taskclear|"
  "taskclearall|"
  "taskdisable|"
  "taskenable|"
  "taskrun|"
  "taskrunat|"
  "taskvalueset|"
  #if FEATURE_STRING_VARIABLES
  "taskvaluesetderived|"
  "taskvaluesetpresentation|"
  #endif // if FEATURE_STRING_VARIABLES
  "taskvaluetoggle|"
  "taskvaluesetandrun|"
  "timerpause|"
  "timerresume|"
  "timerset|"
  "timerset_ms|"
  "timezone|"
  "tone|"
;

#define Int_cmd_u_offset ESPEasy_cmd_e::udpport
const char Internal_commands_u[] PROGMEM =
  "udpport|"
#if FEATURE_ESPEASY_P2P
  "udptest|"
#endif // #if FEATURE_ESPEASY_P2P
  "unit|"
  "unmonitor|"
  "unmonitorrange|"
  "usentp|"
;

#if FEATURE_WIFI || !defined(LIMIT_BUILD_SIZE)
#if FEATURE_WIFI
#define Int_cmd_w_offset ESPEasy_cmd_e::wifiallowap
#else
#define Int_cmd_w_offset ESPEasy_cmd_e::wdconfig
#endif
const char Internal_commands_w[] PROGMEM =
#if FEATURE_WIFI
  "wifiallowap|"
  "wifiapmode|"
  "wificonnect|"
  "wifidisconnect|"
  "wifikey|"
  "wifikey2|"
  "wifimode|"
#if FEATURE_OTA_FW_UPDATE_ESP_HOSTED_MCU
  "wifiotahostedmcu|"
#endif
  "wifiscan|"
  "wifissid|"
  "wifissid2|"
  "wifistamode|"
#endif
#ifndef LIMIT_BUILD_SIZE
  "wdconfig|"
  "wdread|"
#endif // ifndef LIMIT_BUILD_SIZE
#if FEATURE_EEPROM_EXTERNAL
  "writeee|"
#endif // if FEATURE_EEPROM_EXTERNAL
#if FEATURE_RTC_SRAM_STORAGE
  "writertc|"
#endif // if FEATURE_RTC_SRAM_STORAGE
;
#endif

static const char* getInternalCommand_Haystack_Offset(const char firstLetter, int& offset)
{
  const char *haystack = nullptr;

  offset = static_cast<int>(ESPEasy_cmd_e::NotMatched);

  // Keep the offset in sync when adding new commands
  switch (firstLetter)
  {
    case 'a':
    case 'b':
      offset   = 0;
      haystack = Internal_commands_ab;
      break;
    case 'c':
      offset   = static_cast<int>(Int_cmd_c_offset);
      haystack = Internal_commands_c;
      break;
    case 'd':
      offset   = static_cast<int>(Int_cmd_d_offset);
      haystack = Internal_commands_d;
      break;
    case 'e':
      offset   = static_cast<int>(Int_cmd_e_offset);
      haystack = Internal_commands_e;
      break;
    case 'f':
    case 'g':
    case 'h':
    case 'i':
    case 'j':
      offset   = static_cast<int>(Int_cmd_fghij_offset);
      haystack = Internal_commands_fghij;
      break;
    case 'l':
      offset   = static_cast<int>(Int_cmd_l_offset);
      haystack = Internal_commands_l;
      break;
    case 'm':
      offset   = static_cast<int>(Int_cmd_m_offset);
      haystack = Internal_commands_m;
      break;
    case 'n':
    case 'o':
      offset   = static_cast<int>(Int_cmd_no_offset);
      haystack = Internal_commands_no;
      break;
    case 'p':
      offset   = static_cast<int>(Int_cmd_p_offset);
      haystack = Internal_commands_p;
      break;
    case 'r':
      offset   = static_cast<int>(Int_cmd_r_offset);
      haystack = Internal_commands_r;
      break;
    case 's':
      offset   = static_cast<int>(Int_cmd_s_offset);
      haystack = Internal_commands_s;
      break;
    case 't':
      offset   = static_cast<int>(Int_cmd_t_offset);
      haystack = Internal_commands_t;
      break;
    case 'u':
      offset   = static_cast<int>(Int_cmd_u_offset);
      haystack = Internal_commands_u;
      break;
#if FEATURE_WIFI || !defined(LIMIT_BUILD_SIZE)
    case 'w':
      offset   = static_cast<int>(Int_cmd_w_offset);
      haystack = Internal_commands_w;
      break;
#endif

    default:
      return nullptr;
  }
  return haystack;
}


EventValueSourceGroup::Enum getEventValueSourceGroup(ESPEasy_cmd_e cmd)
{
  switch (cmd)
  {
//    case ESPEasy_cmd_e::accessinfo:                 
//    case ESPEasy_cmd_e::asyncevent:                 
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS                
      case ESPEasy_cmd_e::background:                 
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS       
#ifdef USES_C012                                    
//    case ESPEasy_cmd_e::blynkget:                   
#endif // ifdef USES_C012                           
#ifdef USES_C015                                    
      case ESPEasy_cmd_e::blynkset:                   
#endif // ifdef USES_C015                           
//    case ESPEasy_cmd_e::build:                      
      case ESPEasy_cmd_e::clearaccessblock:           
      case ESPEasy_cmd_e::clearpassword:              
      case ESPEasy_cmd_e::clearrtcram:                
#ifdef ESP8266                                      
      case ESPEasy_cmd_e::clearsdkwifi:               
      case ESPEasy_cmd_e::clearwifirfcal:             
#endif // ifdef ESP8266                             
      case ESPEasy_cmd_e::config:                     
      case ESPEasy_cmd_e::controllerdisable:          
      case ESPEasy_cmd_e::controllerenable:           
      case ESPEasy_cmd_e::datetime:                   
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS                
      case ESPEasy_cmd_e::debug:                      
#endif                                              
//    case ESPEasy_cmd_e::dec:                        
      case ESPEasy_cmd_e::deepsleep:                  
      case ESPEasy_cmd_e::delay:                      
#if FEATURE_PLUGIN_PRIORITY                         
      case ESPEasy_cmd_e::disableprioritytask:        
#endif // if FEATURE_PLUGIN_PRIORITY                
      case ESPEasy_cmd_e::dns:                        
      case ESPEasy_cmd_e::dst:                        
#if FEATURE_ETHERNET                                
      case ESPEasy_cmd_e::ethip:                      
      case ESPEasy_cmd_e::ethgateway:                 
      case ESPEasy_cmd_e::ethsubnet:                  
      case ESPEasy_cmd_e::ethdns:                     
//    case ESPEasy_cmd_e::ethdisconnect:              
      case ESPEasy_cmd_e::ethwifimode:                
#endif // FEATURE_ETHERNET                          
#if FEATURE_WIFI                                    
      case ESPEasy_cmd_e::erasesdkwifi:               
#endif                                              
//    case ESPEasy_cmd_e::event:                      
//    case ESPEasy_cmd_e::executerules:               
      case ESPEasy_cmd_e::factoryreset:               
      case ESPEasy_cmd_e::gateway:                    
//    case ESPEasy_cmd_e::gpio:                       
//    case ESPEasy_cmd_e::gpiotoggle:                 
#if FEATURE_WIFI                                    
      case ESPEasy_cmd_e::hiddenssid:                 
#endif                                              
#if FEATURE_I2C                                     
      case ESPEasy_cmd_e::i2cscanner:                 
#endif                                              
//    case ESPEasy_cmd_e::inc:                        
      case ESPEasy_cmd_e::ip:                         
#if FEATURE_USE_IPV6                                
      case ESPEasy_cmd_e::ip6:                        
#endif                                              
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS                
//    case ESPEasy_cmd_e::jsonportstatus:             
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS       
#if FEATURE_LAT_LONG_VAR_CMD                    
      case ESPEasy_cmd_e::latitude:                   
#endif // if FEATURE_LAT_LONG_VAR_CMD           
//    case ESPEasy_cmd_e::let:                        
#if FEATURE_STRING_VARIABLES                    
//    case ESPEasy_cmd_e::letstr:                     
#endif // if FEATURE_STRING_VARIABLES           
//    case ESPEasy_cmd_e::load:                       
//    case ESPEasy_cmd_e::logentry:                   
#if FEATURE_LAT_LONG_VAR_CMD                    
      case ESPEasy_cmd_e::longitude:                  
#endif // if FEATURE_LAT_LONG_VAR_CMD           
//    case ESPEasy_cmd_e::looptimerset:               
//    case ESPEasy_cmd_e::looptimerset_ms:            
//    case ESPEasy_cmd_e::looptimersetandrun:         
//    case ESPEasy_cmd_e::looptimersetandrun_ms:      
//    case ESPEasy_cmd_e::longpulse:                  
//    case ESPEasy_cmd_e::longpulse_ms:               
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS                
//    case ESPEasy_cmd_e::logportstatus:              
//    case ESPEasy_cmd_e::lowmem:                     
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS       
#ifdef USES_P009                                    
//    case ESPEasy_cmd_e::mcpgpio:                    
//    case ESPEasy_cmd_e::mcpgpiorange:               
//    case ESPEasy_cmd_e::mcpgpiopattern:             
//    case ESPEasy_cmd_e::mcpgpiotoggle:              
//    case ESPEasy_cmd_e::mcplongpulse:               
//    case ESPEasy_cmd_e::mcplongpulse_ms:            
//    case ESPEasy_cmd_e::mcpmode:                    
//    case ESPEasy_cmd_e::mcpmoderange:               
//    case ESPEasy_cmd_e::mcppulse:                   
#endif // ifdef USES_P009                           
//    case ESPEasy_cmd_e::monitor:                    
//    case ESPEasy_cmd_e::monitorrange:               
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS                
//    case ESPEasy_cmd_e::malloc:                     
//    case ESPEasy_cmd_e::meminfo:                    
//    case ESPEasy_cmd_e::meminfodetail:              
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS       
      case ESPEasy_cmd_e::name:                       
      case ESPEasy_cmd_e::networkdisable:             
      case ESPEasy_cmd_e::networkenable:              
#if FEATURE_STORE_NETWORK_INTERFACE_SETTINGS        
      case ESPEasy_cmd_e::networkexportconfig:        
      case ESPEasy_cmd_e::networkimportconfig:        
#endif                                              
												    
												    
      case ESPEasy_cmd_e::nosleep:                    
#if FEATURE_NOTIFIER                                
      case ESPEasy_cmd_e::notify:                     
#endif // if FEATURE_NOTIFIER                       
      case ESPEasy_cmd_e::ntphost:                    
#if FEATURE_DALLAS_HELPER && FEATURE_COMMAND_OWSCAN
      case ESPEasy_cmd_e::owscan:                     
#endif // if FEATURE_DALLAS_HELPER && FEATURE_COMMAND_OWSCAN
#ifdef USES_P019                                    
//    case ESPEasy_cmd_e::pcfgpio:                    
//    case ESPEasy_cmd_e::pcfgpiorange:               
//    case ESPEasy_cmd_e::pcfgpiopattern:             
//    case ESPEasy_cmd_e::pcfgpiotoggle:              
//    case ESPEasy_cmd_e::pcflongpulse:               
//    case ESPEasy_cmd_e::pcflongpulse_ms:            
//    case ESPEasy_cmd_e::pcfmode:                    
//    case ESPEasy_cmd_e::pcfmoderange:               
//    case ESPEasy_cmd_e::pcfpulse:                   
#endif // ifdef USES_P019                           
      case ESPEasy_cmd_e::password:                   
#if FEATURE_POST_TO_HTTP                            
      case ESPEasy_cmd_e::posttohttp:                 
#if FEATURE_HTTP_TLS                                
      case ESPEasy_cmd_e::posttohttps:                
#endif // if FEATURE_HTTP_TLS                       
#endif // if FEATURE_POST_TO_HTTP                   
#if FEATURE_CUSTOM_PROVISIONING                     
      case ESPEasy_cmd_e::provision:                  
#endif // if FEATURE_CUSTOM_PROVISIONING            
//    case ESPEasy_cmd_e::pulse:                      
#if FEATURE_MQTT                                    
//    case ESPEasy_cmd_e::publish:                    
//    case ESPEasy_cmd_e::publishr:                   
#endif // if FEATURE_MQTT                           
#if FEATURE_PUT_TO_HTTP                             
      case ESPEasy_cmd_e::puttohttp:                  
#if FEATURE_HTTP_TLS                                
      case ESPEasy_cmd_e::puttohttps:                 
#endif // if FEATURE_HTTP_TLS                       
#endif // if FEATURE_PUT_TO_HTTP                    
//    case ESPEasy_cmd_e::pwm:                        
      case ESPEasy_cmd_e::reboot:                     
//    case ESPEasy_cmd_e::resetflashwritecounter:     
      case ESPEasy_cmd_e::restart:                    
//    case ESPEasy_cmd_e::rtttl:                      
//    case ESPEasy_cmd_e::rules:                      
      case ESPEasy_cmd_e::save:                       
//    case ESPEasy_cmd_e::scheduletaskrun:            
												    
#if FEATURE_SD                                      
      case ESPEasy_cmd_e::sdcard:                     
      case ESPEasy_cmd_e::sdremove:                   
#endif // if FEATURE_SD                             
												    
#if FEATURE_ESPEASY_P2P                             
												    
      case ESPEasy_cmd_e::sendto:                     
#endif // if FEATURE_ESPEASY_P2P                    
#if FEATURE_SEND_TO_HTTP                            
//    case ESPEasy_cmd_e::sendtohttp:                 
#if FEATURE_HTTP_TLS                                
//    case ESPEasy_cmd_e::sendtohttps:                
#endif // if FEATURE_HTTP_TLS                       
#endif // FEATURE_SEND_TO_HTTP                      
//    case ESPEasy_cmd_e::sendtoudp:                  
//    case ESPEasy_cmd_e::sendtoudpmix:               
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS                
      case ESPEasy_cmd_e::serialfloat:                
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS       
      case ESPEasy_cmd_e::settings:                   
#if FEATURE_SERVO                                   
//    case ESPEasy_cmd_e::servo:                      
#endif // if FEATURE_SERVO                          
												    
//    case ESPEasy_cmd_e::status:                     
      case ESPEasy_cmd_e::subnet:                     
#if FEATURE_MQTT                                    
//    case ESPEasy_cmd_e::subscribe:                  
#endif // if FEATURE_MQTT                           
#ifndef BUILD_NO_DIAGNOSTIC_COMMANDS                
//    case ESPEasy_cmd_e::sysload:                    
#endif // ifndef BUILD_NO_DIAGNOSTIC_COMMANDS       
      case ESPEasy_cmd_e::taskclear:                  
      case ESPEasy_cmd_e::taskclearall:               
      case ESPEasy_cmd_e::taskdisable:                
      case ESPEasy_cmd_e::taskenable:                 
//    case ESPEasy_cmd_e::taskrun:                    
//    case ESPEasy_cmd_e::taskrunat:                  
//    case ESPEasy_cmd_e::taskvalueset:               
#if FEATURE_STRING_VARIABLES                    
//    case ESPEasy_cmd_e::taskvaluesetderived:        
//    case ESPEasy_cmd_e::taskvaluesetpresentation:   
#endif // if FEATURE_STRING_VARIABLES           
//    case ESPEasy_cmd_e::taskvaluetoggle:            
//    case ESPEasy_cmd_e::taskvaluesetandrun:         
//    case ESPEasy_cmd_e::timerpause:                 
//    case ESPEasy_cmd_e::timerresume:                
//    case ESPEasy_cmd_e::timerset:                   
//    case ESPEasy_cmd_e::timerset_ms:                
      case ESPEasy_cmd_e::timezone:                   
//    case ESPEasy_cmd_e::tone:                       
      case ESPEasy_cmd_e::udpport:                    
#if FEATURE_ESPEASY_P2P                             
      case ESPEasy_cmd_e::udptest:                    
#endif // if FEATURE_ESPEASY_P2P                    
      case ESPEasy_cmd_e::unit:                       
//    case ESPEasy_cmd_e::unmonitor:                  
//    case ESPEasy_cmd_e::unmonitorrange:             
      case ESPEasy_cmd_e::usentp:                     
#ifndef LIMIT_BUILD_SIZE                            
      case ESPEasy_cmd_e::wdconfig:                   
      case ESPEasy_cmd_e::wdread:                     
#endif // ifndef LIMIT_BUILD_SIZE                   
#if FEATURE_WIFI                                    
      case ESPEasy_cmd_e::wifiallowap:                
      case ESPEasy_cmd_e::wifiapmode:                 
//    case ESPEasy_cmd_e::wificonnect:                
//    case ESPEasy_cmd_e::wifidisconnect:             
      case ESPEasy_cmd_e::wifikey:                    
      case ESPEasy_cmd_e::wifikey2:                   
      case ESPEasy_cmd_e::wifimode:                   
#if FEATURE_OTA_FW_UPDATE_ESP_HOSTED_MCU            
      case ESPEasy_cmd_e::wifiotahostedmcu:           
#endif                                              
      case ESPEasy_cmd_e::wifiscan:                   
      case ESPEasy_cmd_e::wifissid:                   
      case ESPEasy_cmd_e::wifissid2:                  
      case ESPEasy_cmd_e::wifistamode:                
#endif // if FEATURE_WIFI                           
#if FEATURE_EEPROM_EXTERNAL                         
      case ESPEasy_cmd_e::writeee:                    
#endif // if FEATURE_EEPROM_EXTERNAL                
#if FEATURE_RTC_SRAM_STORAGE                        
      case ESPEasy_cmd_e::writertc:                   
#endif // if FEATURE_RTC_SRAM_STORAGE               

      return EventValueSourceGroup::Enum::RESTRICTED;
    default: break;
  }
  return EventValueSourceGroup::Enum::ALL;
}

ESPEasy_cmd_e match_ESPEasy_internal_command(const String& cmd)
{
  START_TIMER;
  ESPEasy_cmd_e res = ESPEasy_cmd_e::NotMatched;

  if (cmd.length() < 2) {
    // No commands less than 2 characters
    return res;
  }

  int offset           = 0;
  const char *haystack = getInternalCommand_Haystack_Offset(cmd[0], offset);

  if (haystack == nullptr) {
/*
    addLog(LOG_LEVEL_ERROR, strformat(
             F("Internal command: No Haystack/offset '%s', offset: %d"),
             cmd.c_str(),
             offset));
*/
    return res;
  }


  if (haystack != nullptr) {
    const int command_i = GetCommandCode(cmd.c_str(), haystack);

    if (command_i != -1) {
      res = static_cast<ESPEasy_cmd_e>(command_i + offset);
    }
/*
    else {
      addLog(LOG_LEVEL_ERROR, strformat(
               F("Internal command: Not found '%s', haystack: %s"),
               cmd.c_str(),
               String(haystack).c_str()));
    }
*/
  }
  STOP_TIMER(COMMAND_DECODE_INTERNAL);
  return res;
}

#ifndef BUILD_NO_DEBUG
bool toString(ESPEasy_cmd_e cmd, String& str)
{
  if (cmd == ESPEasy_cmd_e::NotMatched) {
    return false;
  }
  char c     = 'z';
  bool found = false;
  int  offset;
  const char *haystack = nullptr;

  while (!found && c >= 'a') {
    haystack = getInternalCommand_Haystack_Offset(c, offset);

    if (haystack != nullptr) {
      if (offset <= static_cast<int>(cmd)) {
        found = true;
      }
    }
    --c;
  }

  if (found) {
    const int index = static_cast<int>(cmd) - offset;
/*
    addLog(LOG_LEVEL_INFO, strformat(
             F("Internal command: cmd=%d offset=%d index=%d"),
             static_cast<int>(cmd),
             offset,
             index));
*/

    if ((index >= 0) && (haystack != nullptr)) {
      // Likely long enough to parse any command
      char temp[32]{};
      str = GetTextIndexed(temp, sizeof(temp), index, haystack);
      return !str.isEmpty();
    }
  }
  return false;
}

bool checkAll_internalCommands()
{
  constexpr int last = static_cast<int>(ESPEasy_cmd_e::NotMatched);
  bool no_error      = true;

  for (int i = 0; i < last; ++i) {
    const ESPEasy_cmd_e cmd = static_cast<ESPEasy_cmd_e>(i);
    String cmd_str;

    if (!toString(cmd, cmd_str)) {
      no_error = false;
//      addLog(LOG_LEVEL_ERROR, concat(F("Internal command: no matching string for "), i));
    } else {
      const ESPEasy_cmd_e cmd_found = match_ESPEasy_internal_command(cmd_str);

      if (cmd_found != cmd) {
        if (cmd_str.isEmpty()) {
          addLog(LOG_LEVEL_ERROR, strformat(
                   F("Internal command: mismatch (%d)"), i));
        }
        else {
          addLog(LOG_LEVEL_ERROR, strformat(
                   F("Internal command: mismatch '%s' (%d)"),
                   cmd_str.c_str(),
                   i));
        }
        no_error = false;
      }
    }
  }

  if (no_error) {
    addLog(LOG_LEVEL_INFO, F("Internal command: All checked OK"));
  } 
/*
  else {
    const int index = static_cast<int>(match_ESPEasy_internal_command(F("build")));
    addLog(LOG_LEVEL_ERROR, concat(F("Internal command: index 'build'="), index));
  }
*/
  return no_error;
}

#endif // ifndef BUILD_NO_DEBUG
