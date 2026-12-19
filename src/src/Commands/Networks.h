#ifndef COMMAND_NETWORKS_H
#define COMMAND_NETWORKS_H

#include "../../ESPEasy_common.h"

#include "../Commands/Common.h"

class String;


const __FlashStringHelper* Command_Network_Disable(struct EventStruct *event,
                                                const char         *Line);
const __FlashStringHelper* Command_Network_Enable(struct EventStruct *event,
                                               const char         *Line);

String Command_AccessInfo_Ls(struct EventStruct *event, const char* Line);
String Command_AccessInfo_Clear (struct EventStruct *event, const char* Line);
String Command_DNS (command_case_data& data);
String Command_Gateway (command_case_data& data);
String Command_IP (command_case_data& data);
#if FEATURE_USE_IPV6
String Command_show_all_IP6 (command_case_data& data);
#endif
String Command_Subnet (command_case_data& data);
#if FEATURE_ETHERNET
String Command_ETH_IP (command_case_data& data);
String Command_ETH_Gateway (command_case_data& data);
String Command_ETH_Subnet (command_case_data& data);
String Command_ETH_DNS (command_case_data& data);
String Command_ETH_Wifi_Mode (struct EventStruct *event, const char* Line);
String Command_ETH_Disconnect (struct EventStruct *event, const char* Line);
#endif
#if FEATURE_STORE_NETWORK_INTERFACE_SETTINGS
String Command_Network_ExportConfig (struct EventStruct *event, const char* Line);
String Command_Network_ImportConfig (struct EventStruct *event, const char* Line);
#endif

#endif // COMMAND_NETWORKS_H
