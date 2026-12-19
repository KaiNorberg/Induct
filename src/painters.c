#include "painters.h"

#include <induct/paint.h>
#include <induct/pixel.h>
#include <induct/renderer.h>
#include <induct/widget.h>

#include <reduct/reduct.h>
#include <reduct/schema.h>
#include <reduct/string.h>

#include <math.h>
#include <stddef.h>
#include <string.h>

#define INDUCT_PAINTER_TAU (M_PI * 2)

#define INDUCT_SPINNER_DEFAULT_THICKNESS 2.0
#define INDUCT_SPINNER_MIN_SWEEP (INDUCT_PAINTER_TAU * 0.1)
#define INDUCT_SPINNER_MAX_SWEEP (INDUCT_PAINTER_TAU * 0.4)
#define INDUCT_SPINNER_TRACK_ALPHA 0.20
#define INDUCT_SPINNER_SPIN_RATE (INDUCT_PAINTER_TAU * 0.55)
#define INDUCT_SPINNER_THROB_RATE (INDUCT_PAINTER_TAU * 0.55)
#define INDUCT_SPINNER_SPEED_SWING 0.10

#define INDUCT_CARET_BLINK_NS (INDUCT_NSEC_PER_SEC / 2ULL)

static induct_box_t induct_paint_fill_box(double radius, induct_pixel_t color)
{
    induct_box_t box;
    memset(&box, 0, sizeof(box));

    box.background = color;
    for (uint32_t i = 0; i < 4; i++)
    {
        box.borderRadius[i] = radius;
    }

    return box;
}

typedef struct
{
    double speed;
    double thickness;
} induct_spinner_args_t;

static const reduct_schema_t spinnerSchema[] = {
    REDUCT_SCHEMA_FIELD(induct_spinner_args_t, "speed", speed, FLOAT),
    REDUCT_SCHEMA_FIELD(induct_spinner_args_t, "thickness", thickness, FLOAT),
};

static reduct_schema_id_t spinnerSchemaId;

static reduct_handle_t induct_paint_spinner(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    const induct_paint_t* paint = induct_paint_current();
    if (paint == NULL)
    {
        return REDUCT_HANDLE_NONE();
    }

    induct_spinner_args_t args;
    args.speed = 1.2;
    args.thickness = INDUCT_SPINNER_DEFAULT_THICKNESS;

    if (argc > 0 && !REDUCT_HANDLE_IS_NONE(argv[0]))
    {
        reduct_schema_apply(reduct, spinnerSchemaId, argv[0], REDUCT_SCHEMA_APPLY_NORMAL, &args);
    }

    if (args.thickness <= 0.0)
    {
        return REDUCT_HANDLE_NONE();
    }

    const double width = INDUCT_RECT_WIDTH(paint->rect);
    const double height = INDUCT_RECT_HEIGHT(paint->rect);
    const double radius = fmin(width, height) * 0.5 - args.thickness * 0.5 - 0.5;
    if (radius <= 0.0)
    {
        return REDUCT_HANDLE_NONE();
    }

    const double centerX = paint->rect.left + width * 0.5;
    const double centerY = paint->rect.top + height * 0.5;

    induct_widget_props_t props;
    induct_widget_get_props(paint->widget, &props, paint->now);

    const double time = (double)paint->now * 1e-9 * args.speed;
    const double phase = time * INDUCT_SPINNER_THROB_RATE + M_PI;
    const double pulse = 0.5 - 0.5 * cos(phase);
    const double sweep =
        INDUCT_SPINNER_MIN_SWEEP + (INDUCT_SPINNER_MAX_SWEEP - INDUCT_SPINNER_MIN_SWEEP) * pulse;

    const double swing = INDUCT_SPINNER_SPIN_RATE * INDUCT_SPINNER_SPEED_SWING / INDUCT_SPINNER_THROB_RATE;
    const double startAngle = time * INDUCT_SPINNER_SPIN_RATE + swing * sin(phase);

    induct_pixel_t track = props.color;
    track.a = (uint8_t)((double)track.a * INDUCT_SPINNER_TRACK_ALPHA + 0.5);

    induct_renderer_draw_arc(paint->renderer, centerX, centerY, radius, startAngle, INDUCT_PAINTER_TAU,
        args.thickness, track);
    induct_renderer_draw_arc(paint->renderer, centerX, centerY, radius, startAngle, sweep, args.thickness,
        props.color);

    if (args.speed != 0.0)
    {
        induct_paint_request_frame();
    }

    return REDUCT_HANDLE_NONE();
}

static reduct_handle_t induct_paint_caret(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    (void)reduct;
    (void)argc;
    (void)argv;

    const induct_paint_t* paint = induct_paint_current();
    if (paint == NULL)
    {
        return REDUCT_HANDLE_NONE();
    }

    if (((paint->now / INDUCT_CARET_BLINK_NS) % 2ULL) == 0ULL)
    {
        const double width = INDUCT_RECT_WIDTH(paint->rect);
        const double height = INDUCT_RECT_HEIGHT(paint->rect);
        const double barWidth = fmin(1.5, width);

        if (width > 0.0 && height > 0.0)
        {
            induct_widget_props_t props;
            induct_widget_get_props(paint->widget, &props, paint->now);

            induct_box_t box = induct_paint_fill_box(barWidth * 0.5, props.color);
            induct_renderer_draw_box(paint->renderer,
                INDUCT_RECT(paint->rect.left + (width - barWidth) * 0.5, paint->rect.top, barWidth, height), &box);
        }
    }

    induct_paint_request_frame();

    return REDUCT_HANDLE_NONE();
}

reduct_handle_t induct_painters_init(reduct_t* reduct)
{
    spinnerSchemaId = REDUCT_SCHEMA_NEW(reduct, spinnerSchema);

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 2,
        "spinner", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_paint_spinner),
        "caret", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_paint_caret));
}
