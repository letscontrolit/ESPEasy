#include "../../ESPEasy_common.h"

// EXPERIMENTAL: Keep the destructors of global and static objects out of the build.
//
// For every global/static object with a destructor, the compiler adds a call to __cxa_atexit() to register
// that destructor, to be called on exit(). On ESP32 we never exit, a reboot doesn't call them either,
// so this only adds code, uses some RAM for the registration, and keeps the destructors (and everything
// used by these destructors) in the build.
//
// With this empty version visible to LTO, the compiler can see the arguments are not used and thus can remove
// the calls, and then also the destructors when these are not used elsewhere.
//
// Destructors of objects on the stack or on the heap are not affected.
//
// Do NOT add attributes like 'used', 'weak' or 'noinline', as these may prevent the optimization.

#if defined(ESP32) && FEATURE_SKIP_GLOBAL_DESTRUCTORS

extern "C" int __cxa_atexit(void (*)(void *), void *, void *) noexcept
{
  return 0; // Success
}

#endif // if defined(ESP32) && FEATURE_SKIP_GLOBAL_DESTRUCTORS
