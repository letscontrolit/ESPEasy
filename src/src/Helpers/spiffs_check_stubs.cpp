#include "../../ESPEasy_common.h"

// Stubs to keep the unused SPIFFS consistency check out of the build, saves ~5.5 kB.
//
// ESPEasy never calls SPIFFS.check(), but as it is a virtual function, it is always referenced from the vtable of the
// SPIFFS implementation, and the linker can't know it is never used.
//
// These 3 functions are all references from outside spiffs_check.cpp to the code in spiffs_check.cpp.
// By defining them here, the linker has no need to fetch that object from the Arduino framework library.
//
// N.B. SPIFFS.check() will no longer check or repair anything, so remove this file when that's needed.
//
// The arguments are not used, so there is no need to include the (private) SPIFFS headers.

#if defined(ESP8266) && !defined(USE_LITTLEFS)

extern "C" {

int32_t spiffs_lookup_consistency_check(void *, uint8_t)  { return 0; }

int32_t spiffs_object_index_consistency_check(void *)     { return 0; }

int32_t spiffs_page_consistency_check(void *)             { return 0; }

} // extern "C"

#endif // if defined(ESP8266) && !defined(USE_LITTLEFS)
