#include "../../../ESPEasy_common.h"

#ifdef ESP32
# include <sdkconfig.h>
#endif

// Override of the ESP-IDF lwIP IPv6 route hook.
//
// lwIP ip6_route() routes unscoped IPv6 destinations (global and unique-local)
// without taking the interface route priority into account:
// - Subnet match is only done against static addresses (RFC 5942),
//   so SLAAC addresses (incl. ULA) never match unless it is the exact address.
// - nd6_find_route() picks the first on-link prefix entry (order of received RA),
//   or else the first reachable router of *any* interface, ignoring the destination.
// - netif_default (which follows the route priority) is only used as last resort.
//
// With multiple active interfaces (e.g. WiFi + Ethernet or a PPP modem),
// packets to a ULA (or global) address may thus leave via the wrong interface.
//
// This hook is called by ip6_route() only for destinations without scope/zone
// (so not for link-local) and only when the source address is not scoped.
// It runs in the lwIP (tcpip) context with the core lock held,
// so it must be fast and must not call any ESPEasy/Arduino functions.
//
// Selection:
// 1. Interface with an IPv6 address in the same /64 as the destination.
//    When multiple interfaces match, prefer netif_default.
// 2. netif_default, when it has a valid non-link-local IPv6 address.
// 3. nullptr: let lwIP apply its own routing rules.
//
// The next-hop (on-link neighbor or router) is still determined by lwIP ND6
// for the selected interface.

#if defined(ESP32) && FEATURE_USE_IPV6 && defined(CONFIG_LWIP_HOOK_IP6_ROUTE_DEFAULT)

# include <lwip/netif.h>
# include <lwip/ip6_addr.h>

static bool ESPEasy_netif_usable(const struct netif *netif) { return (netif != nullptr) && netif_is_up(netif) && netif_is_link_up(netif); }

static bool ESPEasy_netif_has_ip6_in_subnet(const struct netif *netif, const ip6_addr_t *dest)
{
  if ((netif == nullptr) || (dest == nullptr)) { return false; }

  for (int i = 0; i < LWIP_IPV6_NUM_ADDRESSES; ++i) {
    if (ip6_addr_isvalid(netif_ip6_addr_state(netif, i)) &&
        !ip6_addr_islinklocal(netif_ip6_addr(netif, i)) &&
        ip6_addr_netcmp_zoneless(dest, netif_ip6_addr(netif, i))) {
      return true;
    }
  }
  return false;
}

static bool ESPEasy_netif_has_routable_ip6(const struct netif *netif)
{
  if (netif == nullptr) { return false; }

  for (int i = 0; i < LWIP_IPV6_NUM_ADDRESSES; ++i) {
    if (ip6_addr_isvalid(netif_ip6_addr_state(netif, i)) &&
        !ip6_addr_islinklocal(netif_ip6_addr(netif, i))) {
      return true;
    }
  }
  return false;
}

extern "C" struct netif* lwip_hook_ip6_route(const ip6_addr_t *src, const ip6_addr_t *dest)
{
  LWIP_UNUSED_ARG(src);

  if ((dest == nullptr) ||
      ip6_addr_ismulticast(dest) ||
      ip6_addr_isloopback(dest) ||
      ip6_addr_islinklocal(dest)) {
    // Leave these to the default lwIP rules
    return nullptr;
  }

  struct netif *default_netif = ESPEasy_netif_usable(netif_default) ? netif_default : nullptr;

  // 1. Destination is in the /64 of one of our addresses
  struct netif *subnet_match = nullptr;
  struct netif *netif        = nullptr;

  NETIF_FOREACH(netif) {
    if (ESPEasy_netif_usable(netif) && ESPEasy_netif_has_ip6_in_subnet(netif, dest)) {
      if (netif == default_netif) {
        return netif;
      }

      if (subnet_match == nullptr) {
        subnet_match = netif;
      }
    }
  }

  if (subnet_match != nullptr) {
    return subnet_match;
  }

  // 2. Use the interface with the highest route priority
  if ((default_netif != nullptr) && ESPEasy_netif_has_routable_ip6(default_netif)) {
    return default_netif;
  }

  // 3. Fall back to default lwIP routing
  return nullptr;
}

#endif // if defined(ESP32) && FEATURE_USE_IPV6 && defined(CONFIG_LWIP_HOOK_IP6_ROUTE_DEFAULT)
