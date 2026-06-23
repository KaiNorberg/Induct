#ifndef INDUCT_RECT_H
#define INDUCT_RECT_H 1

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <reduct/reduct.h>

/**
 * @file rect.h
 * @brief Rectangle definitions
 * @defgroup rect Rectangle
 *
 * @{
 */

/**
 * @brief Rectangle structure.
 * @struct induct_rect_t
 */
typedef struct induct_rect
{
    double left;
    double top;
    double right;
    double bottom;
} induct_rect_t;

/**
 * @brief Empty rectangle constant.
 * @def INDUCT_RECT_EMPTY
 */
#define INDUCT_RECT_EMPTY (induct_rect_t){0, 0, 0, 0}

/**
 * @brief Create a rectangle from a top-left corner and extents.
 *
 * @param _l Left coordinate.
 * @param _t Top coordinate.
 * @param _w Width of the rectangle.
 * @param _h Height of the rectangle.
 */
#define INDUCT_RECT(_l, _t, _w, _h) \
    (induct_rect_t) \
    { \
        (_l), (_t), (_l) + (_w), (_t) + (_h) \
    }

/**
 * @brief Create a rectangle from corner coordinates.
 *
 * @param _l Left coordinate.
 * @param _t Top coordinate.
 * @param _r Right coordinate.
 * @param _b Bottom coordinate.
 */
#define INDUCT_RECT_FROM_CORNERS(_l, _t, _r, _b) \
    (induct_rect_t) \
    { \
        (_l), (_t), (_r), (_b) \
    }

/**
 * @brief Create a rectangle from a center point and extents.
 *
 * @param _x Center x coordinate.
 * @param _y Center y coordinate.
 * @param _w Width of the rectangle.
 * @param _h Height of the rectangle.
 */
#define INDUCT_RECT_FROM_CENTER(_x, _y, _w, _h) \
    (induct_rect_t) \
    { \
        (_x) - ((_w) / 2), (_y) - ((_h) / 2), (_x) + ((_w) / 2), (_y) + ((_h) / 2) \
    }

/**
 * @brief Get the width of a rectangle.
 *
 * @param rect The rectangle.
 */
#define INDUCT_RECT_WIDTH(rect) ((rect).right - (rect).left)

/**
 * @brief Get the height of a rectangle.
 *
 * @param rect The rectangle.
 */
#define INDUCT_RECT_HEIGHT(_rect) ((_rect).bottom - (_rect).top)

/**
 * @brief Get the area of a rectangle.
 *
 * @param _rect The rectangle.
 */
#define INDUCT_RECT_AREA(_rect) (INDUCT_RECT_WIDTH(_rect) * INDUCT_RECT_HEIGHT(_rect))

/**
 * @brief Check if a rectangle is valid (has positive area).
 *
 * @param _rect The rectangle.
 */
#define INDUCT_RECT_VALID(_rect) ((_rect).right > (_rect).left && (_rect).bottom > (_rect).top)

/**
 * @brief Check if two rectangles intersect (including edges)
 *
 * @param _a The first rectangle.
 * @param _b The second rectangle.
 */
#define INDUCT_RECT_OVERLAP(_a, _b) \
    ((_a).left <= (_b).right && (_a).right >= (_b).left && (_a).top <= (_b).bottom && (_a).bottom >= (_b).top)

/**
 * @brief Check if two rectangles intersect (excluding edges).
 *
 * @param _a The first rectangle.
 * @param _b The second rectangle.
 */
#define INDUCT_RECT_OVERLAP_STRICT(_a, _b) \
    ((_a).left < (_b).right && (_a).right > (_b).left && (_a).top < (_b).bottom && (_a).bottom > (_b).top)

/**
 * @brief Get the intersection of two rectangles.
 *
 * @param _a The first rectangle.
 * @param _b The second rectangle.
 */
#define INDUCT_RECT_INTERSECTION(_a, _b) \
    (induct_rect_t) \
    { \
        REDUCT_MAX((_a).left, (_b).left), REDUCT_MAX((_a).top, (_b).top), REDUCT_MIN((_a).right, (_b).right), \
            REDUCT_MIN((_a).bottom, (_b).bottom) \
    }

/**
 * @brief Get the union of two rectangles.
 *
 * @param _a The first rectangle.
 * @param _b The second rectangle.
 */
#define INDUCT_RECT_UNION(_a, _b) \
    (induct_rect_t) \
    { \
        REDUCT_MIN((_a).left, (_b).left), REDUCT_MIN((_a).top, (_b).top), REDUCT_MAX((_a).right, (_b).right), \
            REDUCT_MAX((_a).bottom, (_b).bottom) \
    }

/**
 * @brief Check if a point is inside a rectangle.
 *
 * @param _rect The rectangle.
 * @param _x The x coordinate of the point.
 * @param _y The y coordinate of the point.
 */
#define INDUCT_RECT_CONTAINS(_rect, _x, _y) \
    ((_x) >= (_rect).left && (_x) < (_rect).right && (_y) >= (_rect).top && (_y) < (_rect).bottom)

/**
 * @brief Check if two rectangles are equal.
 *
 * @param _a The first rectangle.
 * @param _b The second rectangle.
 */
#define INDUCT_RECT_EQUALS(_a, _b) \
    ((_a).left == (_b).left && (_a).top == (_b).top && (_a).right == (_b).right && (_a).bottom == (_b).bottom)

/**
 * @brief Offset a rectangle by a given amount.
 *
 * @param _rect The rectangle.
 * @param _x The x offset.
 * @param _y The y offset.
 */
#define INDUCT_RECT_OFFSET(_rect, _x, _y) \
    (induct_rect_t) \
    { \
        (_rect).left + (_x), (_rect).top + (_y), (_rect).right + (_x), (_rect).bottom + (_y) \
    }

/**
 * @brief Expand a rectangle by a given amount.
 *
 * @param _rect The rectangle.
 * @param _x The amount to expand the rectangle by in the x direction.
 * @param _y The amount to expand the rectangle by in the y direction.
 */
#define INDUCT_RECT_EXPAND(_rect, _x, _y) \
    (induct_rect_t) \
    { \
        (_rect).left - (_x), (_rect).top - (_y), (_rect).right + (_x), (_rect).bottom + (_y) \
    }

/**
 * @brief Shrink a rectangle by a given amount.
 *
 * @param _rect The rectangle.
 * @param _x The amount to shrink the rectangle by in the x direction.
 * @param _y The amount to shrink the rectangle by in the y direction.
 */
#define INDUCT_RECT_SHRINK(_rect, _x, _y) \
    (induct_rect_t) \
    { \
        (_rect).left + (_x), (_rect).top + (_y), (_rect).right - (_x), (_rect).bottom - (_y) \
    }

/**
 * @brief Move a rectangle to a new position.
 *
 * @param _rect The rectangle.
 * @param _x The new x coordinate.
 * @param _y The new y coordinate.
 */
#define INDUCT_RECT_MOVE(_rect, _x, _y) \
    (induct_rect_t) \
    { \
        (_x), (_y), (_x) + INDUCT_RECT_WIDTH(_rect), (_y) + INDUCT_RECT_HEIGHT(_rect) \
    }

/**
 * @brief Structure to hold the difference between two rectangles.
 * @struct induct_rect_difference_t
 */
typedef struct induct_rect_difference
{
    induct_rect_t rects[4];
    uint32_t count;
} induct_rect_difference_t;

/**
 * @brief Calculate the difference between two rectangles.
 *
 * This function calculates the parts of rectangle A that are not covered by rectangle B.
 * The result is stored as up to 4 smaller rectangles in the output structure.
 *
 * @param out Pointer to the structure to store the resulting rectangles.
 * @param a The source rectangle.
 * @param b The rectangle to subtract from A.
 */
static inline void induct_rect_difference(induct_rect_difference_t* out, induct_rect_t a, induct_rect_t b)
{
    out->count = 0;

    if (!INDUCT_RECT_OVERLAP(a, b))
    {
        out->rects[out->count++] = a;
        return;
    }

    induct_rect_t intersect = INDUCT_RECT_INTERSECTION(a, b);

    if (intersect.top > a.top)
    {
        out->rects[out->count++] = INDUCT_RECT_FROM_CORNERS(a.left, a.top, a.right, intersect.top);
    }

    if (intersect.bottom < a.bottom)
    {
        out->rects[out->count++] = INDUCT_RECT_FROM_CORNERS(a.left, intersect.bottom, a.right, a.bottom);
    }

    if (intersect.left > a.left)
    {
        out->rects[out->count++] = INDUCT_RECT_FROM_CORNERS(a.left, intersect.top, intersect.left, intersect.bottom);
    }

    if (intersect.right < a.right)
    {
        out->rects[out->count++] = INDUCT_RECT_FROM_CORNERS(intersect.right, intersect.top, a.right, intersect.bottom);
    }
}

/**
 * @brief Clip two rectangles simultaneously against their respective bounding boxes.
 *
 * @param dstBounds The bounding box for the destination rectangle.
 * @param srcBounds The bounding box for the source rectangle.
 * @param dest The destination rectangle to clip.
 * @param src The source rectangle to clip.
 * @return `true` if the resulting rectangles have a positive area, `false` otherwise.
 */
static inline bool induct_rect_clip_dual(induct_rect_t dstBounds, induct_rect_t srcBounds, induct_rect_t* dest,
    induct_rect_t* src)
{
    double width = REDUCT_MIN(INDUCT_RECT_WIDTH(*dest), INDUCT_RECT_WIDTH(*src));
    double height = REDUCT_MIN(INDUCT_RECT_HEIGHT(*dest), INDUCT_RECT_HEIGHT(*src));

    if (dest->left < dstBounds.left)
    {
        int32_t diff = dstBounds.left - dest->left;
        width -= diff;
        src->left += diff;
        dest->left = dstBounds.left;
    }
    if (dest->top < dstBounds.top)
    {
        int32_t diff = dstBounds.top - dest->top;
        height -= diff;
        src->top += diff;
        dest->top = dstBounds.top;
    }
    if (dest->left + width > dstBounds.right)
    {
        width = dstBounds.right - dest->left;
    }
    if (dest->top + height > dstBounds.bottom)
    {
        height = dstBounds.bottom - dest->top;
    }

    if (src->left < srcBounds.left)
    {
        int32_t diff = srcBounds.left - src->left;
        width -= diff;
        dest->left += diff;
        src->left = srcBounds.left;
    }
    if (src->top < srcBounds.top)
    {
        int32_t diff = srcBounds.top - src->top;
        height -= diff;
        dest->top += diff;
        src->top = srcBounds.top;
    }
    if (src->left + width > srcBounds.right)
    {
        width = srcBounds.right - src->left;
    }
    if (src->top + height > srcBounds.bottom)
    {
        height = srcBounds.bottom - src->top;
    }

    if (width <= 0 || height <= 0)
    {
        return false;
    }

    dest->right = dest->left + width;
    dest->bottom = dest->top + height;
    src->right = src->left + width;
    src->bottom = src->top + height;

    return true;
}

/** @} */

#endif
