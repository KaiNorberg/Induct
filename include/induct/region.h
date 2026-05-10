#ifndef INDUCT_REGION_H
#define INDUCT_REGION_H 1

#include "rect.h"

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Region definitions
 * @defgroup comp_libinduct_region Region
 * @ingroup comp_libgfx
 *
 * A region is a collection of rectangles that represent a non-rectangular area.
 *
 * Regions are primarily used for tracking dirty/invalid areas that need to be redrawn.
 *
 * @{
 */

#define INDUCT_REGION_MAX_RECTS 128 ///< The maximum number of rectangles in a region.

/**
 * @brief Region structure.
 * @struct induct_region_t
 */
typedef struct
{
    induct_rect_t rects[INDUCT_REGION_MAX_RECTS];
    uint32_t count;
} induct_region_t;

/**
 * @brief Create a new region.
 */
#define INDUCT_REGION() (induct_region_t){.count = 0}

/**
 * @brief Add a rectangle to a region, potentially merging it with existing rectangles.
 *
 * @param region The region to add the rectangle to.
 * @param rect The rectangle to add.
 */
static inline void induct_region_add(induct_region_t* region, induct_rect_t rect)
{
    if (INDUCT_RECT_AREA(rect) == 0)
    {
        return;
    }

    induct_rect_t newRect = rect;
    for (uint64_t i = 0; i < region->count; i++)
    {
        if (INDUCT_RECT_OVERLAP_STRICT(region->rects[i], rect))
        {
            newRect = INDUCT_RECT_UNION(newRect, region->rects[i]);
            region->rects[i] = region->rects[region->count - 1];
            region->count--;
            i--;
        }
    }

    if (region->count < INDUCT_REGION_MAX_RECTS)
    {
        region->rects[region->count] = newRect;
        region->count++;
    }
    else
    {
        induct_rect_t mergedRect = region->rects[0];
        for (uint64_t i = 1; i < region->count; i++)
        {
            mergedRect = INDUCT_RECT_UNION(mergedRect, region->rects[i]);
        }
        mergedRect = INDUCT_RECT_UNION(mergedRect, newRect);
        region->rects[0] = mergedRect;
        region->count = 1;
    }
}

/**
 * @brief Subtract a rectangle from a region.
 *
 * @param region The region to subtract from.
 * @param subRect The rectangle to subtract.
 */
static inline void induct_region_subtract(induct_region_t* region, induct_rect_t subRect)
{
    induct_region_t result = INDUCT_REGION();
    for (uint64_t i = 0; i < region->count; i++)
    {
        induct_rect_difference_t diff;
        induct_rect_difference(&diff, region->rects[i], subRect);
        for (uint32_t j = 0; j < diff.count; j++)
        {
            induct_region_add(&result, diff.rects[j]);
        }
    }

    *region = result;
}

#endif