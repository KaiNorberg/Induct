#ifndef INDUCT_DEFS_H
#define INDUCT_DEFS_H 1

#if defined(_WIN32) || defined(__CYGWIN__)
#ifdef INDUCT_BUILD_LIB
#define INDUCT_API __declspec(dllexport)
#elif defined(INDUCT_USE_LIB)
#define INDUCT_API __declspec(dllimport)
#else
#define INDUCT_API
#endif
#else
#if __GNUC__ >= 4
#define INDUCT_API __attribute__((visibility("default")))
#else
#define INDUCT_API
#endif
#endif

#include <stdint.h>
#include <time.h>

#endif