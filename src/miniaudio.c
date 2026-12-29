#if defined(__clang__) || (defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6)))
        #define HAS_GCC_DIAGNOSTIC_PRAGMA 1
#else
        #define HAS_GCC_DIAGNOSTIC_PRAGMA 0
#endif

#if HAS_GCC_DIAGNOSTIC_PRAGMA
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wall"
        #pragma GCC diagnostic ignored "-Wextra"
        #pragma GCC diagnostic ignored "-Wpedantic"
        #pragma GCC diagnostic ignored "-Wsign-conversion"
        #pragma GCC diagnostic ignored "-Wmissing-prototypes"
        #pragma GCC diagnostic ignored "-Wcast-qual"
        #pragma GCC diagnostic ignored "-Wconversion"
        #pragma GCC diagnostic ignored "-Wfloat-equal"
        #pragma GCC diagnostic ignored "-Wshadow"
#endif

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#if HAS_GCC_DIAGNOSTIC_PRAGMA
        #pragma GCC diagnostic pop
#endif

#undef HAS_GCC_DIAGNOSTIC_PRAGMA
