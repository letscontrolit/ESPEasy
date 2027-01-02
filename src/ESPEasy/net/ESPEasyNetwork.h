#pragma once

#include "../../ESPEasy_common.h"

#include "../net/DataStructs/MAC_address.h"
#include "../net/DataTypes/NetworkIndex.h"

#include <IPAddress.h>

#if FEATURE_USE_IPV6
# include <vector>

// typedef uint8_t ip6_addr_type_t;
// typedef std::vector<std::pair<IPAddress, ip6_addr_type_t>> IP6Addresses_t;
typedef std::vector<IPAddress> IP6Addresses_t;
#endif // if FEATURE_USE_IPV6


namespace ESPEasy {
namespace net {

// Must be called once per second
void           NetworkDHCPWatchdog();

// Return true when waiting for DHCP longer than set in "Restart network when no DHCP"
// Always false when that setting is 0 (disabled)
bool           NetworkDHCPrestartNeeded(uint16_t waitDHCP_sec);

void           setNetworkMedium(NetworkMedium_t medium);


ESPEasy::net::networkIndex_t getNetworkIndex_defaultNetwork();

// void           NetworkConnectRelaxed();
bool           NetworkConnected(bool force = false);
IPAddress      NetworkLocalIP();
IPAddress      NetworkID();
IPAddress      NetworkBroadcast();
IPAddress      NetworkSubnetMask();
IPAddress      NetworkGatewayIP();
IPAddress      NetworkDnsIP(uint8_t dns_no);

#ifdef ESP8266

// Get the IP address and subnet mask of a network interface.
// Return false when the network interface has no IP address.
bool           getNetworkInterfaceIP(ESPEasy::net::networkIndex_t index,
                                     IPAddress                  & ip,
                                     IPAddress                  & subnet);
#endif // ifdef ESP8266
uint64_t       NetworkConnectDuration_ms();
uint32_t       NetworkConnectCount();

#if FEATURE_USE_IPV6

IPAddress      NetworkLocalIP6();
IPAddress      NetworkGlobalIP6();
IP6Addresses_t NetworkAllIPv6();

bool           IPv6_link_local_from_MAC(const MAC_address& mac,
                                        IPAddress        & ipv6);
bool           is_IPv6_link_local_from_MAC(const MAC_address& mac);

// Assume we're in the same subnet, thus use our own IPv6 global address
bool           IPv6_global_from_MAC(const MAC_address& mac,
                                    IPAddress        & ipv6);
bool           is_IPv6_global_from_MAC(const MAC_address& mac);

#endif // if FEATURE_USE_IPV6
MAC_address    NetworkMacAddress();
String         NetworkGetHostNameFromSettings(bool force_add_unitnr = false);
String         NetworkGetHostname();
String         NetworkCreateRFCCompliantHostname(bool force_add_unitnr = false);
String         makeRFCCompliantName(const String& name,
                                    const char    replaceChar = '-',
                                    const char    allowedChar = '-',
                                    const size_t  maxlength   = 24);
#if FEATURE_WIFI
MAC_address WifiSoftAPmacAddress();
MAC_address WifiSTAmacAddress();
#endif // if FEATURE_WIFI

void        CheckRunningServices(bool force = false);

#if FEATURE_ETHERNET
bool        EthFullDuplex();
bool        EthLinkUp();
uint8_t     EthLinkSpeed();
#endif // if FEATURE_ETHERNET


} // namespace net
} // namespace ESPEasy
