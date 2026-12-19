#pragma once

#include <math.h>
#include <stdint.h>

/**
 * @file pixel.h
 * @brief Pixel definitions
 * @defgroup pixel Pixel
 *
 * @{
 */

/**
 * @brief Pixel structure.
 * @union induct_pixel_t
 */
typedef union induct_pixel {
    struct
    {
        uint8_t b;
        uint8_t g;
        uint8_t r;
        uint8_t a;
    };
    uint32_t argb;
} induct_pixel_t;

/**
 * @brief Create a pixel from ARGB components.
 *
 * @param _a Alpha component.
 * @param _r Red component.
 * @param _g Green component.
 * @param _b Blue component.
 */
#define INDUCT_PIXEL(_a, _r, _g, _b) \
    (induct_pixel_t) \
    { \
        .b = (_b), .g = (_g), .r = (_r), .a = (_a) \
    }

/**
 * @brief Create a pixel from a 32-bit ARGB integer.
 *
 * @param _argb The 32-bit ARGB value.
 */
#define INDUCT_PIXEL_ARGB(_argb) \
    (induct_pixel_t) \
    { \
        .argb = (_argb) \
    }

/**
 * @brief Linearly interpolate between two straight-alpha pixels.
 *
 * @param p1 The first pixel.
 * @param p2 The second pixel.
 * @param t The factor (0.0 to 1.0).
 * @return The interpolated pixel.
 */
static inline induct_pixel_t induct_pixel_lerp(induct_pixel_t p1, induct_pixel_t p2, double t)
{
    if (t <= 0.0)
    {
        return p1;
    }

    if (t >= 1.0)
    {
        return p2;
    }

    const double alpha1 = (double)p1.a / 255.0;
    const double alpha2 = (double)p2.a / 255.0;
    const double outAlpha = alpha1 + (alpha2 - alpha1) * t;
    const uint8_t alpha = (uint8_t)((double)p1.a + ((double)p2.a - (double)p1.a) * t + 0.5);
    if (outAlpha <= 0.0)
    {
        return INDUCT_PIXEL(alpha, 0, 0, 0);
    }

    const double weight1 = (1.0 - t) * alpha1;
    const double weight2 = t * alpha2;
    return INDUCT_PIXEL(alpha,
        (uint8_t)sqrt((weight1 * (double)p1.r * p1.r + weight2 * (double)p2.r * p2.r) / outAlpha + 0.5),
        (uint8_t)sqrt((weight1 * (double)p1.g * p1.g + weight2 * (double)p2.g * p2.g) / outAlpha + 0.5),
        (uint8_t)sqrt((weight1 * (double)p1.b * p1.b + weight2 * (double)p2.b * p2.b) / outAlpha + 0.5));
}

/**
 * @brief Interpolate between two pixels in linear space.
 *
 * @param _p1 The first pixel.
 * @param _p2 The second pixel.
 * @param _t The factor (0.0 to 1.0).
 */
#define INDUCT_PIXEL_LERP(_p1, _p2, _t) induct_pixel_lerp((_p1), (_p2), (_t))

/**
 * @brief Blend two straight-alpha pixels in linear space.
 *
 * Source-over compositing is alpha-correct for both opaque and transparent destinations.
 *
 * @param dest The destination pixel.
 * @param src The source pixel.
 * @return The blended pixel.
 */
static inline induct_pixel_t induct_pixel_blend(induct_pixel_t dest, induct_pixel_t src)
{
    if (src.a == 0)
    {
        return dest;
    }

    if (src.a == 255)
    {
        return src;
    }

    const double srcAlpha = (double)src.a / 255.0;
    const double destAlpha = (double)dest.a / 255.0;
    const double destWeight = destAlpha * (1.0 - srcAlpha);
    const double outAlpha = srcAlpha + destWeight;
    const uint8_t alpha = (uint8_t)((double)src.a + (double)dest.a * (1.0 - srcAlpha) + 0.5);
    if (outAlpha <= 0.0)
    {
        return INDUCT_PIXEL(alpha, 0, 0, 0);
    }

    return INDUCT_PIXEL(alpha,
        (uint8_t)sqrt((srcAlpha * (double)src.r * src.r + destWeight * (double)dest.r * dest.r) / outAlpha + 0.5),
        (uint8_t)sqrt((srcAlpha * (double)src.g * src.g + destWeight * (double)dest.g * dest.g) / outAlpha + 0.5),
        (uint8_t)sqrt((srcAlpha * (double)src.b * src.b + destWeight * (double)dest.b * dest.b) / outAlpha + 0.5));
}

/**
 * @brief Blend two pixels in linear space.
 *
 * @param _dest The destination pixel.
 * @param _src The source pixel.
 */
#define INDUCT_PIXEL_BLEND(_dest, _src) induct_pixel_blend((_dest), (_src))

#define INDUCT_PIXEL_WHITE INDUCT_PIXEL(0xFF, 0xFF, 0xFF, 0xFF) ///< Pure white pixel constant.

#define INDUCT_PIXEL_BLACK INDUCT_PIXEL(0xFF, 0, 0, 0) ///< Pure black pixel constant.

#define INDUCT_PIXEL_TRANSPARENT INDUCT_PIXEL(0, 0, 0, 0) ///< Transparent pixel constant.

/** @} */