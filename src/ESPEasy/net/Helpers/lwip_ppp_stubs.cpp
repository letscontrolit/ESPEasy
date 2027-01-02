#include "../../../ESPEasy_common.h"

#ifdef ESP32
# include <sdkconfig.h>
#endif

// Stubs to keep the unused lwIP PPP stack out of the build, saves ~20 kB.
//
// The ESP-IDF libraries are built with CONFIG_LWIP_PPP_SUPPORT enabled, as it is needed for the PPP modem (NW005).
// Because of that, lwip_init() and esp_netif always reference the PPP code, also when FEATURE_PPP_MODEM is disabled,
// and the linker can't know this code is never used.
//
// These 8 functions are all references from outside the PPP code to the PPP code.
// By defining them here, the linker has no need to fetch the PPP objects from liblwip.a and libesp_netif.a.
//
// They are 'weak' on purpose: When the Arduino PPP library is part of the build, it does fetch these PPP objects,
// and then the original functions must be used, instead of causing 'multiple definition' linker errors.
// So to actually reduce the build size, the PPP library must be in lib_ignore of the PIO env.
//
// The arguments are not used, so there is no need to include the (private) ESP-IDF headers.

#if defined(ESP32) && !FEATURE_PPP_MODEM && defined(CONFIG_LWIP_PPP_SUPPORT)

# include <esp_err.h>
# include <stddef.h>

# define ESPEASY_PPP_STUB  __attribute__((weak, used))

extern "C" {

// Called from lwip_init()
ESPEASY_PPP_STUB int       ppp_init(void)                                       { return 0; }

// Called from esp_netif, only for a PPP netif.
// Returning nullptr makes esp_netif_new() fail for a PPP netif, so the others can't be reached.
ESPEASY_PPP_STUB void*     esp_netif_new_ppp(void *, const void *)              { return nullptr; }

ESPEASY_PPP_STUB void      esp_netif_destroy_ppp(void *)                        {}

ESPEASY_PPP_STUB esp_err_t esp_netif_start_ppp(void *)                          { return ESP_ERR_NOT_SUPPORTED; }

ESPEASY_PPP_STUB esp_err_t esp_netif_stop_ppp(void *)                           { return ESP_ERR_NOT_SUPPORTED; }

ESPEASY_PPP_STUB esp_err_t esp_netif_ppp_set_auth_internal(void *,
                                                           int,
                                                           const char *,
                                                           const char *)        { return ESP_ERR_NOT_SUPPORTED; }

ESPEASY_PPP_STUB esp_err_t esp_netif_ppp_set_default_netif(void *)              { return ESP_ERR_NOT_SUPPORTED; }

ESPEASY_PPP_STUB esp_err_t esp_netif_lwip_ppp_input(void *, void *, size_t, void *) { return ESP_ERR_NOT_SUPPORTED; }

} // extern "C"

#endif // if defined(ESP32) && !FEATURE_PPP_MODEM && defined(CONFIG_LWIP_PPP_SUPPORT)
