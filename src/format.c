#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include <induct/format.h>
#include <induct/widget.h>

typedef struct induct_flex_axis
{
    bool horizontal;
    bool reverse;
} induct_flex_axis_t;

typedef struct induct_flex_item
{
    induct_widget_t* widget;
    induct_widget_props_t props;
    double basis;
    double contentMain;
    double hypotheticalMain;
    double targetMain;
    double hypotheticalCross;
    double usedCross;
    double minMain;
    double maxMain;
    double minCross;
    double maxCross;
    double mainBox;
    double crossBox;
    double mainExtra;
    double crossExtra;
    double grow;
    double shrink;
    induct_align_self_t align;
    bool frozen;
    bool minViolated;
    bool maxViolated;
} induct_flex_item_t;

typedef struct induct_flex_line
{
    uint32_t offset;
    uint32_t count;
    double cross;
    double crossOffset;
} induct_flex_line_t;

static inline induct_flex_axis_t induct_format_axis(induct_flex_direction_t direction)
{
    switch (direction)
    {
    case INDUCT_FLEX_DIRECTION_ROW:
    {
        return (induct_flex_axis_t){true, false};
    }
    case INDUCT_FLEX_DIRECTION_ROW_REVERSE:
    {
        return (induct_flex_axis_t){true, true};
    }
    case INDUCT_FLEX_DIRECTION_COLUMN:
    {
        return (induct_flex_axis_t){false, false};
    }
    case INDUCT_FLEX_DIRECTION_COLUMN_REVERSE:
    {
        return (induct_flex_axis_t){false, true};
    }
    default:
    {
        return (induct_flex_axis_t){true, false};
    }
    }
}

static inline induct_align_self_t induct_format_align_self(induct_align_items_t alignItems)
{
    switch (alignItems)
    {
    case INDUCT_ALIGN_ITEMS_FLEX_START:
    {
        return INDUCT_ALIGN_SELF_FLEX_START;
    }
    case INDUCT_ALIGN_ITEMS_FLEX_END:
    {
        return INDUCT_ALIGN_SELF_FLEX_END;
    }
    case INDUCT_ALIGN_ITEMS_CENTER:
    {
        return INDUCT_ALIGN_SELF_CENTER;
    }
    case INDUCT_ALIGN_ITEMS_BASELINE:
    {
        return INDUCT_ALIGN_SELF_BASELINE;
    }
    case INDUCT_ALIGN_ITEMS_STRETCH:
    {
        return INDUCT_ALIGN_SELF_STRETCH;
    }
    default:
    {
        return INDUCT_ALIGN_SELF_STRETCH;
    }
    }
}

static inline double induct_format_horizontal_extra(induct_widget_props_t* props)
{
    return props->marginLeft + props->marginRight + props->borderWidthLeft + props->borderWidthRight +
        props->paddingLeft + props->paddingRight;
}

static inline double induct_format_vertical_extra(induct_widget_props_t* props)
{
    return props->marginTop + props->marginBottom + props->borderWidthTop + props->borderWidthBottom +
        props->paddingTop + props->paddingBottom;
}

static inline double induct_format_horizontal_box(induct_widget_props_t* props)
{
    return props->borderWidthLeft + props->borderWidthRight + props->paddingLeft + props->paddingRight;
}

static inline double induct_format_vertical_box(induct_widget_props_t* props)
{
    return props->borderWidthTop + props->borderWidthBottom + props->paddingTop + props->paddingBottom;
}

static inline double induct_format_measure_cache(induct_widget_t* widget, bool horizontal, double value)
{
    if (horizontal)
    {
        widget->intrinsicWidth = value;
        widget->dirty &= ~INDUCT_DIRTY_MEASURE_WIDTH;
    }
    else
    {
        widget->intrinsicHeight = value;
        widget->dirty &= ~INDUCT_DIRTY_MEASURE_HEIGHT;
    }

    return value;
}

static void induct_format_measure_content(induct_renderer_t* renderer, const induct_widget_t* widget,
    const induct_widget_props_t* props, uint64_t now, double* width, double* height)
{
    assert(width != NULL);
    assert(height != NULL);

    *width = 0.0;
    *height = 0.0;

    if (renderer == NULL)
    {
        return;
    }

    if (widget->content != NULL)
    {
        const char* font = widget->font != NULL ? widget->font->chars : NULL;
        const size_t fontLength = widget->font != NULL ? widget->font->length : 0;

        induct_rect_t box;
        induct_renderer_measure_text(renderer, font, fontLength, props->fontSize, props->fontWeight,
            widget->content->chars, widget->content->length, &box);

        *width = fmax(*width, INDUCT_RECT_WIDTH(box));
        *height = fmax(*height, INDUCT_RECT_HEIGHT(box));
    }

    if (widget->image != NULL)
    {
        double imageWidth = 0.0;
        double imageHeight = 0.0;

        if (induct_renderer_measure_image(renderer, widget->image->chars, widget->image->length, now, &imageWidth,
                &imageHeight))
        {
            *width = fmax(*width, imageWidth);
            *height = fmax(*height, imageHeight);
        }
    }
}

static double induct_format_intrinsic_size(induct_renderer_t* renderer, induct_widget_t* widget, bool horizontal,
    uint64_t now)
{
    /// @see [https://www.w3.org/TR/css-flexbox-1/#intrinsic-sizes](W3 CSS Flexbox 1 - Intrinsic Sizes)

    assert(widget != NULL);

    induct_dirty_t measureFlag = horizontal ? INDUCT_DIRTY_MEASURE_WIDTH : INDUCT_DIRTY_MEASURE_HEIGHT;
    if ((widget->dirty & measureFlag) == 0)
    {
        return horizontal ? widget->intrinsicWidth : widget->intrinsicHeight;
    }

    induct_widget_props_t props;
    induct_widget_get_props(widget, &props, now);

    if (props.display == INDUCT_DISPLAY_NONE)
    {
        return induct_format_measure_cache(widget, horizontal, 0.0);
    }

    uint32_t count = 0;
    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        count++;
    }
    if (count == 0)
    {
        double width = 0.0;
        double height = 0.0;
        induct_format_measure_content(renderer, widget, &props, now, &width, &height);

        return induct_format_measure_cache(widget, horizontal, horizontal ? width : height);
    }

    induct_flex_axis_t axis = induct_format_axis(props.flexDirection);
    bool parallel = (axis.horizontal == horizontal);

    double gap = 0.0;
    if (parallel)
    {
        gap = axis.horizontal ? props.columnGap : props.rowGap;
    }

    double sum = 0.0;
    double largest = 0.0;
    uint32_t itemCount = 0;
    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_widget_props_t childProps;
        induct_widget_get_props(child, &childProps, now);

        if (childProps.display == INDUCT_DISPLAY_NONE)
        {
            continue;
        }

        double minSize = horizontal ? childProps.minWidth : childProps.minHeight;
        double maxSize = horizontal ? childProps.maxWidth : childProps.maxHeight;
        double extra =
            horizontal ? induct_format_horizontal_extra(&childProps) : induct_format_vertical_extra(&childProps);

        double content;
        if (parallel && childProps.flexBasis >= 0.0)
        {
            content = childProps.flexBasis;
        }
        else
        {
            content = induct_format_intrinsic_size(renderer, child, horizontal, now);
        }

        double outer = REDUCT_CLAMP(content, (minSize > 0.0) ? minSize : 0.0, maxSize);
        if (outer < 0.0)
        {
            outer = 0.0;
        }
        outer += extra;

        sum += outer;
        if (outer > largest)
        {
            largest = outer;
        }
        itemCount++;
    }

    if (!parallel)
    {
        return induct_format_measure_cache(widget, horizontal, largest);
    }
    return induct_format_measure_cache(widget, horizontal, (itemCount > 1) ? sum + (double)(itemCount - 1) * gap : sum);
}

static void induct_format_clear(induct_widget_t* widget)
{
    assert(widget != NULL);

    widget->layout = INDUCT_RECT_EMPTY;

    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_format_clear(child);
    }
}

static uint32_t induct_format_collect_lines(induct_flex_item_t* items, uint32_t count, induct_flex_line_t* lines,
    double innerMain, double gap, bool wrap)
{
    /// @see [https://www.w3.org/TR/css-flexbox-1/#algorithm-line-breaking](W3 CSS Flexbox 1 - Line Breaking)

    if (!wrap)
    {
        lines[0].offset = 0;
        lines[0].count = count;
        return 1;
    }

    uint32_t lineCount = 0;
    uint32_t lineStart = 0;
    double lineSize = 0.0;
    bool hasItems = false;

    for (uint32_t i = 0; i < count; i++)
    {
        double outer = items[i].hypotheticalMain + items[i].mainExtra;
        if (outer < 0.0)
        {
            outer = 0.0;
        }

        if (hasItems && lineSize + gap + outer > innerMain)
        {
            lines[lineCount].offset = lineStart;
            lines[lineCount].count = i - lineStart;
            lineCount++;
            lineStart = i;
            lineSize = 0.0;
            hasItems = false;
        }

        lineSize += outer + ((hasItems) ? gap : 0.0);
        hasItems = true;
    }

    lines[lineCount].offset = lineStart;
    lines[lineCount].count = count - lineStart;
    lineCount++;

    return lineCount;
}

static void induct_format_resolve_flexible_lengths(induct_flex_item_t* items, uint32_t count, double innerMain,
    double gap)
{
    /// @see [https://www.w3.org/TR/css-flexbox-1/#resolve-flexible-lengths](W3 CSS Flexbox 1 - Resolve Flexible
    /// Lengths)

    double gapTotal = (count > 1) ? (double)(count - 1) * gap : 0.0;

    double hypotheticalTotal = gapTotal;
    for (uint32_t i = 0; i < count; i++)
    {
        hypotheticalTotal += items[i].hypotheticalMain + items[i].mainExtra;
    }
    bool grow = hypotheticalTotal < innerMain;

    for (uint32_t i = 0; i < count; i++)
    {
        induct_flex_item_t* item = &items[i];

        item->targetMain = item->basis;
        item->frozen = false;
        item->minViolated = false;
        item->maxViolated = false;

        if ((grow && item->grow == 0.0) || (!grow && item->shrink == 0.0) ||
            (grow && item->hypotheticalMain > item->basis) || (!grow && item->hypotheticalMain < item->basis))
        {
            item->targetMain = item->hypotheticalMain;
            item->frozen = true;
        }
    }

    while (true)
    {
        bool allFrozen = true;
        double unfrozenFactors = 0.0;
        double unfrozenScaled = 0.0;
        double freeSpace = innerMain - gapTotal;

        for (uint32_t i = 0; i < count; i++)
        {
            induct_flex_item_t* item = &items[i];

            if (item->frozen)
            {
                freeSpace -= item->targetMain + item->mainExtra;
                continue;
            }

            allFrozen = false;
            freeSpace -= item->basis + item->mainExtra;

            if (grow)
            {
                unfrozenFactors += item->grow;
            }
            else
            {
                unfrozenFactors += item->shrink;
                unfrozenScaled += item->shrink * item->basis;
            }
        }

        if (allFrozen)
        {
            break;
        }

        if (unfrozenFactors > 0.0 && unfrozenFactors < 1.0)
        {
            double scaled = freeSpace * unfrozenFactors;
            if (fabs(scaled) < fabs(freeSpace))
            {
                freeSpace = scaled;
            }
        }

        double totalViolation = 0.0;
        for (uint32_t i = 0; i < count; i++)
        {
            induct_flex_item_t* item = &items[i];
            if (item->frozen)
            {
                continue;
            }

            double unclamped;
            if (grow)
            {
                double ratio = (unfrozenFactors > 0.0) ? item->grow / unfrozenFactors : 0.0;
                unclamped = item->basis + ratio * freeSpace;
            }
            else
            {
                double ratio = (unfrozenScaled > 0.0) ? item->shrink * item->basis / unfrozenScaled : 0.0;
                unclamped = item->basis - ratio * fabs(freeSpace);
            }

            double minMain = (item->minMain > 0.0) ? item->minMain : 0.0;
            if (!grow && item->contentMain > minMain)
            {
                minMain = item->contentMain;
            }
            item->targetMain = REDUCT_CLAMP(unclamped, minMain, item->maxMain);
            item->minViolated = item->targetMain > unclamped;
            item->maxViolated = item->targetMain < unclamped;
            totalViolation += item->targetMain - unclamped;
        }

        if (totalViolation == 0.0)
        {
            for (uint32_t i = 0; i < count; i++)
            {
                items[i].frozen = true;
            }
            break;
        }

        bool freezeMin = totalViolation > 0.0;
        for (uint32_t i = 0; i < count; i++)
        {
            induct_flex_item_t* item = &items[i];
            if (item->frozen)
            {
                continue;
            }
            if (freezeMin ? item->minViolated : item->maxViolated)
            {
                item->frozen = true;
            }
        }
    }
}

static void induct_format_layout_flex(induct_renderer_t* renderer, induct_widget_t* widget, uint64_t now)
{
    /// @see [https://www.w3.org/TR/css-flexbox-1/#layout-algorithm](W3 CSS Flexbox 1 Layout Algorithm)

    assert(widget != NULL);

    reduct_t* reduct = widget->ctx->reduct;

    induct_widget_props_t props;
    induct_widget_get_props(widget, &props, now);

    if (props.display == INDUCT_DISPLAY_NONE)
    {
        induct_format_clear(widget);
        return;
    }

    /// @todo 'grid' is not implemented yet, and currently falls back to flex layout.
    induct_flex_axis_t axis = induct_format_axis(props.flexDirection);

    const induct_rect_t content = induct_widget_content_rect(&props, widget->layout);
    const double contentLeft = content.left;
    const double contentTop = content.top;
    const double contentRight = content.right;
    const double contentBottom = content.bottom;

    const double innerMain = axis.horizontal ? INDUCT_RECT_WIDTH(content) : INDUCT_RECT_HEIGHT(content);
    const double innerCross = axis.horizontal ? INDUCT_RECT_HEIGHT(content) : INDUCT_RECT_WIDTH(content);

    double mainGap = axis.horizontal ? props.columnGap : props.rowGap;

    uint32_t count = 0;
    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        count++;
    }
    if (count == 0)
    {
        widget->contentWidth = 0.0;
        widget->contentHeight = 0.0;
        return;
    }

    induct_flex_item_t* items = malloc(count * sizeof(induct_flex_item_t));
    if (items == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    uint32_t itemCount = 0;
    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_flex_item_t* item = &items[itemCount];
        induct_widget_get_props(child, &item->props, now);

        if (item->props.display == INDUCT_DISPLAY_NONE)
        {
            induct_format_clear(child);
            continue;
        }

        item->widget = child;
        item->mainBox =
            axis.horizontal ? induct_format_horizontal_box(&item->props) : induct_format_vertical_box(&item->props);
        item->crossBox =
            axis.horizontal ? induct_format_vertical_box(&item->props) : induct_format_horizontal_box(&item->props);
        item->mainExtra =
            axis.horizontal ? induct_format_horizontal_extra(&item->props) : induct_format_vertical_extra(&item->props);
        item->crossExtra =
            axis.horizontal ? induct_format_vertical_extra(&item->props) : induct_format_horizontal_extra(&item->props);

        item->minMain = axis.horizontal ? item->props.minWidth : item->props.minHeight;
        item->maxMain = axis.horizontal ? item->props.maxWidth : item->props.maxHeight;
        item->minCross = axis.horizontal ? item->props.minHeight : item->props.minWidth;
        item->maxCross = axis.horizontal ? item->props.maxHeight : item->props.maxWidth;

        item->grow = item->props.flexGrow;
        item->shrink = item->props.flexShrink;

        item->basis = (item->props.flexBasis >= 0.0)
            ? item->props.flexBasis
            : induct_format_intrinsic_size(renderer, child, axis.horizontal, now);

        // @see [https://www.w3.org/TR/css-flexbox-1/#min-size-auto](W3 CSS Flexbox 1 - Automatic Minimum Size of Flex
        // Items)
        item->contentMain = (item->props.overflow == INDUCT_OVERFLOW_HIDDEN)
            ? 0.0
            : induct_format_intrinsic_size(renderer, child, axis.horizontal, now);

        item->hypotheticalMain = REDUCT_CLAMP(item->basis, item->minMain, item->maxMain);
        if (item->hypotheticalMain < 0.0)
        {
            item->hypotheticalMain = 0.0;
        }

        double crossContent = induct_format_intrinsic_size(renderer, child, !axis.horizontal, now);
        item->hypotheticalCross =
            REDUCT_CLAMP(crossContent, (item->minCross > 0.0) ? item->minCross : 0.0, item->maxCross);
        if (item->hypotheticalCross < 0.0)
        {
            item->hypotheticalCross = 0.0;
        }

        itemCount++;
    }
    if (itemCount == 0)
    {
        widget->contentWidth = 0.0;
        widget->contentHeight = 0.0;
        free(items);
        return;
    }

    induct_flex_line_t* lines = malloc(itemCount * sizeof(induct_flex_line_t));
    if (lines == NULL)
    {
        free(items);
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    uint32_t lineCount = induct_format_collect_lines(items, itemCount, lines, innerMain, mainGap,
        props.flexWrap != INDUCT_FLEX_WRAP_NOWRAP);

    if (lineCount == 1)
    {
        lines[0].cross = innerCross;
    }
    else
    {
        for (uint32_t l = 0; l < lineCount; l++)
        {
            double largest = 0.0;
            for (uint32_t i = 0; i < lines[l].count; i++)
            {
                induct_flex_item_t* item = &items[lines[l].offset + i];
                double outer = item->hypotheticalCross + item->crossExtra;
                if (outer > largest)
                {
                    largest = outer;
                }
            }
            lines[l].cross = largest;
        }
    }

    double lineGap = axis.horizontal ? props.rowGap : props.columnGap;
    double linesTotal = (lineCount > 1) ? (double)(lineCount - 1) * lineGap : 0.0;
    for (uint32_t l = 0; l < lineCount; l++)
    {
        linesTotal += lines[l].cross;
    }
    double freeCross = innerCross - linesTotal;

    induct_align_content_t alignContent = props.alignContent;
    if (freeCross < 0.0)
    {
        if (alignContent == INDUCT_ALIGN_CONTENT_SPACE_BETWEEN)
        {
            alignContent = INDUCT_ALIGN_CONTENT_FLEX_START;
        }
        else if (alignContent == INDUCT_ALIGN_CONTENT_SPACE_AROUND)
        {
            alignContent = INDUCT_ALIGN_CONTENT_CENTER;
        }
    }

    double crossStart = 0.0;
    double crossSpacing = 0.0;
    if (lineCount > 1)
    {
        switch (alignContent)
        {
        case INDUCT_ALIGN_CONTENT_STRETCH:
        {
            if (freeCross > 0.0)
            {
                double share = freeCross / (double)lineCount;
                for (uint32_t l = 0; l < lineCount; l++)
                {
                    lines[l].cross += share;
                }
            }
            break;
        }
        case INDUCT_ALIGN_CONTENT_FLEX_END:
        {
            crossStart = freeCross;
            break;
        }
        case INDUCT_ALIGN_CONTENT_CENTER:
        {
            crossStart = freeCross / 2.0;
            break;
        }
        case INDUCT_ALIGN_CONTENT_SPACE_BETWEEN:
        {
            crossSpacing = freeCross / (double)(lineCount - 1);
            break;
        }
        case INDUCT_ALIGN_CONTENT_SPACE_AROUND:
        {
            crossSpacing = freeCross / (double)lineCount;
            crossStart = crossSpacing / 2.0;
            break;
        }
        case INDUCT_ALIGN_CONTENT_FLEX_START:
        default:
        {
            break;
        }
        }
    }

    double crossOffsetFlow = crossStart;
    for (uint32_t l = 0; l < lineCount; l++)
    {
        lines[l].crossOffset = crossOffsetFlow;
        crossOffsetFlow += lines[l].cross + lineGap + crossSpacing;
    }

    bool crossReverse = (props.flexWrap == INDUCT_FLEX_WRAP_WRAP_REVERSE);
    double contentCrossStart = axis.horizontal ? contentTop : contentLeft;
    double contentCrossEnd = axis.horizontal ? contentBottom : contentRight;

    for (uint32_t l = 0; l < lineCount; l++)
    {
        induct_flex_line_t* line = &lines[l];

        induct_format_resolve_flexible_lengths(&items[line->offset], line->count, innerMain, mainGap);

        double outerTotal = (line->count > 1) ? (double)(line->count - 1) * mainGap : 0.0;
        for (uint32_t i = 0; i < line->count; i++)
        {
            outerTotal += items[line->offset + i].targetMain + items[line->offset + i].mainExtra;
        }
        double freeSpace = innerMain - outerTotal;

        induct_justify_content_t justify = props.justifyContent;
        if (freeSpace < 0.0)
        {
            if (justify == INDUCT_JUSTIFY_CONTENT_SPACE_BETWEEN)
            {
                justify = INDUCT_JUSTIFY_CONTENT_FLEX_START;
            }
            else if (justify == INDUCT_JUSTIFY_CONTENT_SPACE_AROUND)
            {
                justify = INDUCT_JUSTIFY_CONTENT_CENTER;
            }
        }

        double startOffset = 0.0;
        double spacing = 0.0;
        switch (justify)
        {
        case INDUCT_JUSTIFY_CONTENT_FLEX_START:
        {
            break;
        }
        case INDUCT_JUSTIFY_CONTENT_FLEX_END:
        {
            startOffset = freeSpace;
            spacing = 0.0;
            break;
        }
        case INDUCT_JUSTIFY_CONTENT_CENTER:
        {
            startOffset = freeSpace / 2.0;
            spacing = 0.0;
            break;
        }
        case INDUCT_JUSTIFY_CONTENT_SPACE_BETWEEN:
        {
            startOffset = 0.0;
            spacing = (line->count > 1) ? freeSpace / (double)(line->count - 1) : 0.0;
            break;
        }
        case INDUCT_JUSTIFY_CONTENT_SPACE_AROUND:
        {
            spacing = freeSpace / (double)line->count;
            startOffset = spacing / 2.0;
            break;
        }
        default:
        {
            startOffset = 0.0;
            spacing = 0.0;
            break;
        }
        }

        double offset = startOffset;
        for (uint32_t i = 0; i < line->count; i++)
        {
            induct_flex_item_t* item = &items[line->offset + i];

            /// @todo Baseline alignment requires text measurement.
            item->align = (item->props.alignSelf == INDUCT_ALIGN_SELF_AUTO) ? induct_format_align_self(props.alignItems)
                                                                            : item->props.alignSelf;
            if (item->align == INDUCT_ALIGN_SELF_BASELINE)
            {
                item->align = INDUCT_ALIGN_SELF_FLEX_START;
            }

            if (item->align == INDUCT_ALIGN_SELF_STRETCH && item->maxCross == DBL_MAX)
            {
                item->usedCross = REDUCT_CLAMP(line->cross - item->crossExtra, item->minCross, item->maxCross);
                if (item->usedCross < 0.0)
                {
                    item->usedCross = 0.0;
                }
            }
            else
            {
                item->usedCross = item->hypotheticalCross;
            }

            double outerMain = item->targetMain + item->mainExtra;
            double outerCross = item->usedCross + item->crossExtra;

            double marginMainStart;
            if (axis.horizontal)
            {
                marginMainStart = axis.reverse ? contentRight - offset - outerMain : contentLeft + offset;
            }
            else
            {
                marginMainStart = axis.reverse ? contentBottom - offset - outerMain : contentTop + offset;
            }

            double itemCrossOffset;
            switch (item->align)
            {
            case INDUCT_ALIGN_SELF_FLEX_END:
            {
                itemCrossOffset = line->cross - outerCross;
                break;
            }
            case INDUCT_ALIGN_SELF_CENTER:
            {
                itemCrossOffset = (line->cross - outerCross) / 2.0;
                break;
            }
            case INDUCT_ALIGN_SELF_FLEX_START:
            case INDUCT_ALIGN_SELF_STRETCH:
            case INDUCT_ALIGN_SELF_BASELINE:
            case INDUCT_ALIGN_SELF_AUTO:
            {
                itemCrossOffset = 0.0;
                break;
            }
            default:
            {
                itemCrossOffset = 0.0;
                break;
            }
            }
            double crossFlow = line->crossOffset + itemCrossOffset;
            double marginCrossStart =
                crossReverse ? contentCrossEnd - crossFlow - outerCross : contentCrossStart + crossFlow;

            const induct_rect_t oldLayout = item->widget->layout;

            if (axis.horizontal)
            {
                item->widget->layout.left = marginMainStart + item->props.marginLeft;
                item->widget->layout.right = item->widget->layout.left + item->targetMain + item->mainBox;
                item->widget->layout.top = marginCrossStart + item->props.marginTop;
                item->widget->layout.bottom = item->widget->layout.top + item->usedCross + item->crossBox;
            }
            else
            {
                item->widget->layout.top = marginMainStart + item->props.marginTop;
                item->widget->layout.bottom = item->widget->layout.top + item->targetMain + item->mainBox;
                item->widget->layout.left = marginCrossStart + item->props.marginLeft;
                item->widget->layout.right = item->widget->layout.left + item->usedCross + item->crossBox;
            }

            const induct_rect_t newLayout = item->widget->layout;
            const bool rectChanged = !INDUCT_RECT_EQUALS(oldLayout, newLayout);

            if ((item->widget->dirty & (INDUCT_DIRTY_PROPS | INDUCT_DIRTY_STRUCTURE | INDUCT_DIRTY_LAYOUT)) != 0 ||
                rectChanged)
            {
                induct_format_layout_flex(renderer, item->widget, now);
            }

            offset += outerMain + mainGap + spacing;
        }
    }

    double maxRight = 0.0;
    double maxBottom = 0.0;
    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_widget_props_t childProps;
        induct_widget_get_props(child, &childProps, now);
        if (childProps.display == INDUCT_DISPLAY_NONE)
        {
            continue;
        }

        if (child->layout.right - contentLeft > maxRight)
        {
            maxRight = child->layout.right - contentLeft;
        }
        if (child->layout.bottom - contentTop > maxBottom)
        {
            maxBottom = child->layout.bottom - contentTop;
        }
    }

    widget->contentWidth = maxRight;
    widget->contentHeight = maxBottom;

    free(lines);
    free(items);
}

void induct_format_layout(induct_renderer_t* renderer, induct_widget_t* widget, double viewportWidth,
    double viewportHeight, uint64_t now)
{
    assert(widget != NULL);

    induct_widget_ctx_t* ctx = widget->ctx;
    if (ctx->layoutWidth != viewportWidth || ctx->layoutHeight != viewportHeight)
    {
        ctx->layoutWidth = viewportWidth;
        ctx->layoutHeight = viewportHeight;
        induct_widget_mark_dirty(widget, INDUCT_DIRTY_LAYOUT);
    }

    if ((widget->dirty &
            (INDUCT_DIRTY_PROPS | INDUCT_DIRTY_STRUCTURE | INDUCT_DIRTY_MEASURE_WIDTH | INDUCT_DIRTY_MEASURE_HEIGHT |
                INDUCT_DIRTY_LAYOUT)) == 0)
    {
        return;
    }

    induct_widget_props_t props;
    induct_widget_get_props(widget, &props, now);

    if (props.display == INDUCT_DISPLAY_NONE)
    {
        induct_format_clear(widget);
        return;
    }

    double availableWidth = viewportWidth - induct_format_horizontal_extra(&props);
    double availableHeight = viewportHeight - induct_format_vertical_extra(&props);
    if (availableWidth < 0.0)
    {
        availableWidth = 0.0;
    }
    if (availableHeight < 0.0)
    {
        availableHeight = 0.0;
    }

    double width = REDUCT_CLAMP(availableWidth, props.minWidth, props.maxWidth);
    double height = REDUCT_CLAMP(availableHeight, props.minHeight, props.maxHeight);
    if (width < 0.0)
    {
        width = 0.0;
    }
    if (height < 0.0)
    {
        height = 0.0;
    }

    widget->layout.left = props.marginLeft;
    widget->layout.top = props.marginTop;
    widget->layout.right = widget->layout.left + width + induct_format_horizontal_box(&props);
    widget->layout.bottom = widget->layout.top + height + induct_format_vertical_box(&props);

    induct_format_layout_flex(renderer, widget, now);
}

#ifdef INDUCT_TESTING

#include <string.h>

#include "test.h"

static induct_widget_props_t induct_test_props(void)
{
    induct_widget_props_t props;
    induct_widget_props_init(&props);
    props.display = INDUCT_DISPLAY_INITIAL;
    props.alignSelf = INDUCT_ALIGN_SELF_INITIAL;
    props.flexDirection = INDUCT_FLEX_DIRECTION_INITIAL;
    props.flexWrap = INDUCT_FLEX_WRAP_INITIAL;
    props.justifyContent = INDUCT_JUSTIFY_CONTENT_INITIAL;
    props.flexGrow = INDUCT_FLEX_GROW_INITIAL;
    return props;
}

static induct_widget_t* induct_test_widget(reduct_t* reduct, induct_widget_t* parent, induct_widget_props_t props)
{
    induct_widget_t* widget = induct_widget_new(reduct, parent);
    induct_widget_set_props(widget, &props, 0);
    return widget;
}

INDUCT_TEST_DEFINE(layout_column_fixed)
{
    induct_widget_props_t props = induct_test_props();
    props.flexDirection = INDUCT_FLEX_DIRECTION_COLUMN;
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, props);

    for (uint32_t i = 0; i < 3; i++)
    {
        props = induct_test_props();
        props.flexBasis = 50.0;
        induct_test_widget(inductTestReduct, root, props);
    }

    induct_format_layout(NULL, root, 200, 200, 0);

    INDUCT_TEST_ASSERT_RECT(root->layout, 0, 0, 200, 200);
    induct_widget_t* child = root->children;
    INDUCT_TEST_ASSERT_RECT(child->layout, 0, 0, 200, 50);
    child = child->sibling;
    INDUCT_TEST_ASSERT_RECT(child->layout, 0, 50, 200, 100);
    child = child->sibling;
    INDUCT_TEST_ASSERT_RECT(child->layout, 0, 100, 200, 150);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_row_grow)
{
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, induct_test_props());

    induct_widget_props_t props = induct_test_props();
    props.flexBasis = 50.0;
    props.flexGrow = 1.0;
    induct_widget_t* first = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    props.flexGrow = 3.0;
    induct_widget_t* second = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 200, 100, 0);

    INDUCT_TEST_ASSERT_RECT(root->layout, 0, 0, 200, 100);
    INDUCT_TEST_ASSERT_RECT(first->layout, 0, 0, 75, 100);
    INDUCT_TEST_ASSERT_RECT(second->layout, 75, 0, 200, 100);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_shrink)
{
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, induct_test_props());

    induct_widget_props_t props = induct_test_props();
    props.flexBasis = 100.0;
    induct_widget_t* first = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 100.0;
    induct_widget_t* second = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 100, 100, 0);

    INDUCT_TEST_ASSERT_RECT(first->layout, 0, 0, 50, 100);
    INDUCT_TEST_ASSERT_RECT(second->layout, 50, 0, 100, 100);

    induct_widget_free(root);

    root = induct_test_widget(inductTestReduct, NULL, induct_test_props());

    props = induct_test_props();
    props.flexBasis = 100.0;
    props.flexShrink = 1.0;
    first = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 100.0;
    props.flexShrink = 3.0;
    second = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 100, 100, 0);

    INDUCT_TEST_ASSERT_RECT(first->layout, 0, 0, 75, 100);
    INDUCT_TEST_ASSERT_RECT(second->layout, 75, 0, 100, 100);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_box_model)
{
    induct_widget_props_t props = induct_test_props();
    props.paddingLeft = 10.0;
    props.paddingTop = 10.0;
    props.paddingRight = 10.0;
    props.paddingBottom = 10.0;
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    props.paddingLeft = 10.0;
    props.paddingRight = 10.0;
    props.paddingTop = 5.0;
    props.paddingBottom = 5.0;
    props.borderWidthLeft = 2.0;
    props.borderWidthRight = 2.0;
    induct_widget_t* child = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 20.0;
    induct_widget_t* grandChild = induct_test_widget(inductTestReduct, child, props);

    induct_format_layout(NULL, root, 200, 200, 0);

    INDUCT_TEST_ASSERT_RECT(root->layout, 0, 0, 200, 200);
    INDUCT_TEST_ASSERT_RECT(child->layout, 10, 10, 84, 190);
    INDUCT_TEST_ASSERT_RECT(grandChild->layout, 22, 15, 42, 185);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_justify_content)
{
    induct_widget_props_t props = induct_test_props();
    props.justifyContent = INDUCT_JUSTIFY_CONTENT_CENTER;
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* child = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 200, 100, 0);
    INDUCT_TEST_ASSERT_RECT(child->layout, 75, 0, 125, 100);
    induct_widget_free(root);

    props = induct_test_props();
    props.justifyContent = INDUCT_JUSTIFY_CONTENT_FLEX_END;
    root = induct_test_widget(inductTestReduct, NULL, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    child = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 200, 100, 0);
    INDUCT_TEST_ASSERT_RECT(child->layout, 150, 0, 200, 100);
    induct_widget_free(root);

    props = induct_test_props();
    props.justifyContent = INDUCT_JUSTIFY_CONTENT_SPACE_BETWEEN;
    root = induct_test_widget(inductTestReduct, NULL, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* first = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* second = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 200, 100, 0);
    INDUCT_TEST_ASSERT_RECT(first->layout, 0, 0, 50, 100);
    INDUCT_TEST_ASSERT_RECT(second->layout, 150, 0, 200, 100);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_align_items)
{
    induct_widget_props_t props = induct_test_props();
    props.alignItems = INDUCT_ALIGN_ITEMS_FLEX_START;
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    props.minHeight = 30.0;
    induct_widget_t* first = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    props.minHeight = 30.0;
    props.alignSelf = INDUCT_ALIGN_SELF_CENTER;
    induct_widget_t* second = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 200, 100, 0);

    INDUCT_TEST_ASSERT_RECT(first->layout, 0, 0, 50, 30);
    INDUCT_TEST_ASSERT_RECT(second->layout, 50, 35, 100, 65);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_gap)
{
    induct_widget_props_t props = induct_test_props();
    props.columnGap = 10.0;
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* first = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* second = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 200, 100, 0);

    INDUCT_TEST_ASSERT_RECT(first->layout, 0, 0, 50, 100);
    INDUCT_TEST_ASSERT_RECT(second->layout, 60, 0, 110, 100);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_display_none)
{
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, induct_test_props());

    induct_widget_props_t props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* first = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    props.display = INDUCT_DISPLAY_NONE;
    induct_widget_t* hidden = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* last = induct_test_widget(inductTestReduct, root, props);

    induct_format_layout(NULL, root, 200, 100, 0);

    INDUCT_TEST_ASSERT_RECT(first->layout, 0, 0, 50, 100);
    INDUCT_TEST_ASSERT_RECT(last->layout, 50, 0, 100, 100);
    INDUCT_TEST_ASSERT_RECT(hidden->layout, 0, 0, 0, 0);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(layout_reflow_on_move)
{
    induct_widget_props_t props = induct_test_props();
    props.flexDirection = INDUCT_FLEX_DIRECTION_ROW;
    props.justifyContent = INDUCT_JUSTIFY_CONTENT_CENTER;
    induct_widget_t* root = induct_test_widget(inductTestReduct, NULL, props);

    props = induct_test_props();
    props.flexBasis = 50.0;
    induct_widget_t* child = induct_test_widget(inductTestReduct, root, props);

    props = induct_test_props();
    props.flexDirection = INDUCT_FLEX_DIRECTION_ROW;
    props.flexBasis = 40.0;
    induct_widget_t* grandChild = induct_test_widget(inductTestReduct, child, props);

    induct_format_layout(NULL, root, 200, 100, 0);
    INDUCT_TEST_ASSERT_RECT(child->layout, 75, 0, 125, 100);
    INDUCT_TEST_ASSERT_RECT(grandChild->layout, 75, 0, 115, 100);

    root->dirty = INDUCT_DIRTY_NONE;
    child->dirty = INDUCT_DIRTY_NONE;
    grandChild->dirty = INDUCT_DIRTY_NONE;

    induct_format_layout(NULL, root, 300, 100, 0);
    INDUCT_TEST_ASSERT_RECT(child->layout, 125, 0, 175, 100);
    INDUCT_TEST_ASSERT_RECT(grandChild->layout, 125, 0, 165, 100);

    induct_widget_free(root);
}

#endif /* INDUCT_TESTING */
