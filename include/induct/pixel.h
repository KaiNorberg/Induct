#ifndef INDUCT_PIXEL_H
#define INDUCT_PIXEL_H 1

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
 * @brief Linearly interpolate between two pixels in linear space.
 *
 * @param _p1 The first pixel.
 * @param _p2 The second pixel.
 * @param _t The factor (0.0 to 1.0).
 */
#define INDUCT_PIXEL_LERP(_p1, _p2, _t) \
    (((_t) <= 0.0) ? (_p1) \
                   : (((_t) >= 1.0) ? (_p2) \
                                    : (induct_pixel_t){.a = (uint8_t)((_p1).a + ((_p2).a - (_p1).a) * (_t) + 0.5), \
                                          .r = (uint8_t)sqrt((1.0 - (_t)) * (double)(_p1).r * (_p1).r + \
                                              (_t) * (double)(_p2).r * (_p2).r + 0.5), \
                                          .g = (uint8_t)sqrt((1.0 - (_t)) * (double)(_p1).g * (_p1).g + \
                                              (_t) * (double)(_p2).g * (_p2).g + 0.5), \
                                          .b = (uint8_t)sqrt((1.0 - (_t)) * (double)(_p1).b * (_p1).b + \
                                              (_t) * (double)(_p2).b * (_p2).b + 0.5)}))

/**
 * @brief Blend two pixels in linear space.
 *
 * @param _dest The destination pixel.
 * @param _src The source pixel.
 */
#define INDUCT_PIXEL_BLEND(_dest, _src) \
    (((_src).a == 0) \
            ? (_dest) \
            : (((_src).a == 255) \
                      ? (_src) \
                      : (induct_pixel_t){.a = (uint8_t)((_src).a + (_dest).a * (1.0 - (_src).a / 255.0) + 0.5), \
                            .r = (uint8_t)sqrt((double)(_src).r * (_src).r * ((_src).a / 255.0) + \
                                (double)(_dest).r * (_dest).r * (1.0 - ((_src).a / 255.0)) + 0.5), \
                            .g = (uint8_t)sqrt((double)(_src).g * (_src).g * ((_src).a / 255.0) + \
                                (double)(_dest).g * (_dest).g * (1.0 - ((_src).a / 255.0)) + 0.5), \
                            .b = (uint8_t)sqrt((double)(_src).b * (_src).b * ((_src).a / 255.0) + \
                                (double)(_dest).b * (_dest).b * (1.0 - ((_src).a / 255.0)) + 0.5)}))

#define INDUCT_PIXEL_WHITE INDUCT_PIXEL(0xFF, 0xFF, 0xFF, 0xFF) ///< Pure white pixel constant.

#define INDUCT_PIXEL_BLACK INDUCT_PIXEL(0xFF, 0, 0, 0) ///< Pure black pixel constant.

#define INDUCT_PIXEL_TRANSPARENT INDUCT_PIXEL(0, 0, 0, 0) ///< Transparent pixel constant.

/** @} */

#endif
