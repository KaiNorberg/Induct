#ifndef INDUCT_UTILS_H
#define INDUCT_UTILS_H 1

#include <stdint.h>

/**
 * @file utils.h
 * @brief Utils
 * @defgroup utils Utils
 *
 * @{
 */

#define INDUCT_MAX(_a, _b) (((_a) > (_b)) ? (_a) : (_b))

#define INDUCT_MIN(_a, _b) (((_a) < (_b)) ? (_a) : (_b))

#define INDUCT_CLAMP(_v, _min, _max) (INDUCT_MAX(_min, INDUCT_MIN(_v, _max)))

#define INDUCT_LERP(_a, _b, _t) ((_a) + ((_b) - (_a)) * (_t))

/** @} */

#endif