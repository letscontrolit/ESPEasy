#include "../../ESPEasy_common.h"

// Compact replacement for atof() of the C library, saves ~7 kB.
//
// The atof() in the C library uses strtod(), which needs a lot of code to get the last bit of a double right for any input.
// On ESP8266 it is only used via String::toFloat() and String::toDouble().
// By defining atof() here, the linker has no need to fetch strtod() from the C library.
//
// Accuracy:
// - Up to 15 digits and an exponent within +/- 22: Exactly the same result as strtod()
// - Otherwise the result can differ in the last few bits of the double, which is far below the resolution of a float.
//
// Differences with strtod(): Hexadecimal notation (0x...) is not supported, as ESPEasy handles that in Numerical.cpp

#if FEATURE_COMPACT_ATOF

extern "C" double atof(const char *str)
{
  while (*str == ' ' || (*str >= '\t' && *str <= '\r')) { ++str; }

  const bool negative = *str == '-';

  if (negative || (*str == '+')) { ++str; }

  uint64_t mantissa = 0;
  int  exponent     = 0;
  bool hasDigits    = false;
  bool hasPoint     = false;

  for (;; ++str) {
    if ((*str == '.') && !hasPoint) {
      hasPoint = true;
      continue;
    }
    const uint8_t digit = *str - '0';

    if (digit > 9) { break; }
    hasDigits = true;

    if (mantissa <= (UINT64_MAX - 9) / 10) {
      mantissa = mantissa * 10 + digit;

      if (hasPoint) { --exponent; }
    } else if (!hasPoint) {
      ++exponent; // No room for more digits, only keep the magnitude
    }
  }

  double result = 0.0;

  if (hasDigits) {
    if ((*str | 0x20) == 'e') {
      ++str;
      const bool negativeExp = *str == '-';

      if (negativeExp || (*str == '+')) { ++str; }
      int exp = 0;

      for (uint8_t digit = *str - '0'; digit <= 9; digit = *++str - '0') {
        if (exp < 10000) { exp = exp * 10 + digit; }
      }
      exponent += negativeExp ? -exp : exp;
    }
    result = mantissa;

    if (mantissa != 0) {
      const bool divide  = exponent < 0;
      uint32_t remaining = divide ? -exponent : exponent;

      if (remaining > 400) { remaining = 400; } // Already 0 or infinite

      while (remaining != 0) {
        // Max. 10^256 per step, as 10^309 and up doesn't fit in a double
        uint32_t step = remaining > 256 ? 256 : remaining;
        remaining -= step;

        // Powers up to 10^22 are exact in a double
        double scale = 1.0;
        double power = 10.0;

        while (true) {
          if (step & 1) { scale *= power; }
          step >>= 1;

          if (step == 0) { break; }
          power *= power;
        }

        if (divide) {
          result /= scale;
        } else {
          result *= scale;
        }
      }
    }
  } else {
    const char c0 = hasPoint ? '\0' : (str[0] | 0x20);

    if ((c0 == 'n') && ((str[1] | 0x20) == 'a') && ((str[2] | 0x20) == 'n')) {
      result = __builtin_nan("");
    } else if ((c0 == 'i') && ((str[1] | 0x20) == 'n') && ((str[2] | 0x20) == 'f')) {
      result = __builtin_inf();
    } else {
      return 0.0; // Not a number, so don't return -0.0
    }
  }
  return negative ? -result : result;
}

#endif // if FEATURE_COMPACT_ATOF
