#include <induct/paint.h>
#include <induct/renderer.h>
#include <induct/widget.h>

#include <reduct/reduct.h>
#include <reduct/schema.h>

#include <math.h>
#include <stddef.h>

#define INDUCT_SPINNER_DOTS_MIN 2
#define INDUCT_SPINNER_DOTS_MAX 32
#define INDUCT_SPINNER_TAU 6.283185307179586

typedef struct
{
    double speed;
    double dots;
    double thickness;
} induct_spinner_args_t;

static const reduct_schema_t spinnerSchema[] = {
    REDUCT_SCHEMA_FIELD(induct_spinner_args_t, "speed", speed, FLOAT),
    REDUCT_SCHEMA_FIELD(induct_spinner_args_t, "dots", dots, FLOAT),
    REDUCT_SCHEMA_FIELD(induct_spinner_args_t, "thickness", thickness, FLOAT),
};

static reduct_schema_id_t inductSpinnerSchemaId;

static reduct_handle_t induct_spinner_paint(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    const induct_paint_t* paint = induct_paint_current();
    if (paint == NULL)
    {
        return REDUCT_HANDLE_NONE();
    }

    induct_spinner_args_t args;
    args.speed = 1.2;
    args.dots = 12.0;
    args.thickness = 5.5;

    if (argc > 0 && !REDUCT_HANDLE_IS_NONE(argv[0]))
    {
        reduct_schema_apply(reduct, inductSpinnerSchemaId, argv[0], REDUCT_SCHEMA_APPLY_NORMAL, &args);
    }

    int32_t dots = (int32_t)(args.dots + 0.5);
    if (dots < INDUCT_SPINNER_DOTS_MIN)
    {
        dots = INDUCT_SPINNER_DOTS_MIN;
    }
    if (dots > INDUCT_SPINNER_DOTS_MAX)
    {
        dots = INDUCT_SPINNER_DOTS_MAX;
    }

    const double width = INDUCT_RECT_WIDTH(paint->rect);
    const double height = INDUCT_RECT_HEIGHT(paint->rect);
    const double radius = fmin(width, height) * 0.5 - args.thickness;
    if (radius <= 0.0)
    {
        return REDUCT_HANDLE_NONE();
    }

    const double centerX = paint->rect.left + width * 0.5;
    const double centerY = paint->rect.top + height * 0.5;

    const double phase = fmod(paint->now * 1e-9 * args.speed, 1.0) * INDUCT_SPINNER_TAU;

    induct_widget_props_t props;
    induct_widget_get_props(paint->widget, &props, paint->now);

    for (int32_t i = 0; i < dots; i++)
    {
        const double angle = phase + (INDUCT_SPINNER_TAU * (double)i) / (double)dots;
        const double fade = (double)(i + 1) / (double)dots;

        induct_pixel_t color = props.color;
        color.a = (uint8_t)((double)color.a * fade);

        induct_renderer_draw_circle(paint->renderer, centerX + cos(angle) * radius, centerY + sin(angle) * radius,
            args.thickness, color);
    }

    induct_paint_request_frame();

    return REDUCT_HANDLE_NONE();
}

REDUCT_MODULE_EXPORT reduct_handle_t reduct_module_init(reduct_t* reduct)
{
    inductSpinnerSchemaId = REDUCT_SCHEMA_NEW(reduct, spinnerSchema);

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 1, "spinner",
        REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_spinner_paint));
}
