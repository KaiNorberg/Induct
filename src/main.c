#include <induct/defs.h>
#include <induct/format.h>
#include <induct/renderer.h>
#include <induct/utf8.h>
#include <induct/view.h>
#include <induct/widget.h>
#include <induct/window.h>
#include <reduct/handle.h>
#include <reduct/reduct.h>
#include <reduct/schema.h>

#include "keys.h"
#include "painters.h"

#include <math.h>
#include <time.h>

#ifdef INDUCT_TESTING
#include "test.h"
#endif

#define INDUCT_CONFIG_MAX_STRING 256

#define INDUCT_ANIMATION_FRAME_INTERVAL (INDUCT_NSEC_PER_SEC / 60)
#define INDUCT_ICON_CORNER_RATIO 0.22
#define INDUCT_ICON_GLYPH_RATIO 0.72

static const uint32_t inductAppIconSizes[] = {16, 24, 32, 48, 64, 128, 256};
static const size_t inductAppIconSizeCount = sizeof(inductAppIconSizes) / sizeof(inductAppIconSizes[0]);

typedef struct
{
    char renderer[INDUCT_CONFIG_MAX_STRING];
    char title[INDUCT_CONFIG_MAX_STRING];
    char font[INDUCT_CONFIG_MAX_STRING];
    double fontWeight;
    char iconFont[INDUCT_CONFIG_MAX_STRING];
    char iconGlyph[INDUCT_CONFIG_MAX_STRING];
    char iconImage[INDUCT_CONFIG_MAX_STRING];
    uint32_t iconColor;
    uint32_t iconBackground;
    int32_t width;
    int32_t height;
    int32_t minWidth;
    int32_t minHeight;
    bool resizable;
    bool movable;
} induct_config_t;

static induct_window_t* induct_active_window = NULL;

static const reduct_schema_t configSchema[] = {
    REDUCT_SCHEMA_FIELD(induct_config_t, "renderer", renderer, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "title", title, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "font", font, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "font-weight", fontWeight, FLOAT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "icon-font", iconFont, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "icon-glyph", iconGlyph, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "icon-image", iconImage, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "icon-color", iconColor, UINT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "icon-background", iconBackground, UINT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "width", width, INT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "height", height, INT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "min-width", minWidth, INT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "min-height", minHeight, INT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "resizable", resizable, BOOL),
    REDUCT_SCHEMA_FIELD(induct_config_t, "movable", movable, BOOL),
};

static uint64_t induct_app_now(void)
{
    struct timespec timestamp;
    clock_gettime(CLOCK_MONOTONIC, &timestamp);
    return (uint64_t)timestamp.tv_sec * INDUCT_NSEC_PER_SEC + (uint64_t)timestamp.tv_nsec;
}

static bool induct_app_render_icon_size(induct_renderer_t* renderer, uint32_t size, const char* imagePath,
    bool useImage, const char* fontPath, const char* glyph, size_t glyphLength, induct_pixel_t foreground,
    induct_pixel_t background, uint64_t now, induct_pixel_t* pixels)
{
    const induct_texture_t texture = induct_renderer_create_texture(renderer, size, size, NULL);
    if (texture == INDUCT_TEXTURE_INVALID)
    {
        return false;
    }

    induct_renderer_push_target(renderer, texture);

    bool success = true;
    if (useImage)
    {
        induct_renderer_push_blend_mode(renderer, INDUCT_BLEND_NONE);
        induct_renderer_draw_image(renderer, imagePath, strlen(imagePath),
            INDUCT_RECT(0, 0, (double)size, (double)size), INDUCT_IMAGE_FIT_CONTAIN, INDUCT_PIXEL_WHITE, now);
        induct_renderer_pop_blend_mode(renderer);
    }
    else
    {
        induct_renderer_push_blend_mode(renderer, INDUCT_BLEND_ALPHA);

        const double radius = (double)size * INDUCT_ICON_CORNER_RATIO;
        induct_box_t box = {0};
        box.background = background;
        for (uint32_t i = 0; i < 4; i++)
        {
            box.borderRadius[i] = radius;
        }
        induct_renderer_draw_box(renderer, INDUCT_RECT(0, 0, (double)size, (double)size), &box);

        const double glyphSize = fmax(1.0, round((double)size * INDUCT_ICON_GLYPH_RATIO));
        const size_t fontLength = strlen(fontPath);
        induct_font_metrics_t metrics;
        induct_rect_t textBox = INDUCT_RECT_EMPTY;
        if (!induct_renderer_text_metrics(renderer, fontPath, fontLength, glyphSize, 0.0, &metrics))
        {
            success = false;
        }
        else
        {
            induct_renderer_measure_text(renderer, fontPath, fontLength, glyphSize, 0.0, glyph, glyphLength,
                &textBox);
            if (!INDUCT_RECT_VALID(textBox))
            {
                success = false;
            }
            else
            {
                const double x = ((double)size - INDUCT_RECT_WIDTH(textBox)) * 0.5;
                const double y = ((double)size - (metrics.ascent + metrics.descent)) * 0.5 + metrics.ascent;
                induct_renderer_draw_text(renderer, fontPath, fontLength, glyphSize, 0.0, x, y, glyph, glyphLength,
                    foreground);
            }
        }

        induct_renderer_pop_blend_mode(renderer);
    }

    if (success)
    {
        induct_renderer_read_texture(renderer, texture, INDUCT_RECT(0, 0, (double)size, (double)size), pixels);
    }

    induct_renderer_pop_target(renderer);
    induct_renderer_destroy_texture(renderer, texture);
    return success;
}

static void induct_app_apply_icon(induct_renderer_t* renderer, induct_window_t* window, const induct_config_t* config)
{
    const bool hasImage = config->iconImage[0] != '\0';
    const bool hasGlyph = config->iconGlyph[0] != '\0';
    if (!hasImage && !hasGlyph)
    {
        return;
    }

    const uint64_t now = induct_app_now();

    bool useImage = false;
    if (hasImage)
    {
        double width = 0.0;
        double height = 0.0;
        if (induct_renderer_measure_image(renderer, config->iconImage, strlen(config->iconImage), now, &width,
                &height))
        {
            useImage = true;
        }
        else
        {
            fprintf(stderr, "induct: icon: failed to load icon image '%s'\n", config->iconImage);
            if (hasGlyph)
            {
                fprintf(stderr, "induct: icon: falling back to the icon glyph\n");
            }
        }
    }

    const char* glyph = config->iconGlyph;
    const size_t glyphLength = strlen(glyph);
    const char* iconFont = config->iconFont;
    bool useGlyph = false;
    if (!useImage && hasGlyph)
    {
        if (iconFont[0] == '\0')
        {
            fprintf(stderr, "induct: icon: no icon font has been provided\n");
        }
        else
        {
            induct_font_metrics_t metrics;
            if (induct_renderer_text_metrics(renderer, iconFont, strlen(iconFont), 16.0, 0.0, &metrics))
            {
                useGlyph = true;
            }
            else
            {
                fprintf(stderr, "induct: icon: failed to load the icon font '%s'\n", iconFont);
            }
        }
    }

    if (!useImage && !useGlyph)
    {
        return;
    }

    induct_window_icon_t* windowIcons = calloc(inductAppIconSizeCount, sizeof(induct_window_icon_t));
    induct_pixel_t** pixelSets = calloc(inductAppIconSizeCount, sizeof(induct_pixel_t*));
    if (windowIcons == NULL || pixelSets == NULL)
    {
        fprintf(stderr, "induct: icon: out of memory\n");
        free(windowIcons);
        free(pixelSets);
        return;
    }

    const induct_pixel_t foreground = INDUCT_PIXEL_ARGB(config->iconColor);
    const induct_pixel_t background = INDUCT_PIXEL_ARGB(config->iconBackground);

    bool success = true;
    for (size_t i = 0; i < inductAppIconSizeCount; i++)
    {
        const uint32_t size = inductAppIconSizes[i];
        induct_pixel_t* pixels = calloc((size_t)size * (size_t)size, sizeof(induct_pixel_t));
        if (pixels == NULL)
        {
            fprintf(stderr, "induct: icon: out of memory\n");
            success = false;
            break;
        }

        pixelSets[i] = pixels;
        if (!induct_app_render_icon_size(renderer, size, config->iconImage, useImage,
                useImage ? NULL : iconFont, glyph, glyphLength, foreground, background, now, pixels))
        {
            success = false;
            break;
        }

        windowIcons[i].width = size;
        windowIcons[i].height = size;
        windowIcons[i].pixels = pixels;
    }

    if (success)
    {
        induct_window_set_icon(window, windowIcons, inductAppIconSizeCount);
    }

    for (size_t i = 0; i < inductAppIconSizeCount; i++)
    {
        free(pixelSets[i]);
    }
    free(pixelSets);
    free(windowIcons);
}

static reduct_handle_t induct_app(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    REDUCT_ERROR_ASSERT(reduct, argc == 3, "induct: app: expected 3 arguments");
    REDUCT_ERROR_ASSERT_AT(reduct, argv[0], REDUCT_HANDLE_IS_LIST(argv[0]),
        "induct: app: expected config to be a list");
    REDUCT_ERROR_ASSERT_AT(reduct, argv[1], REDUCT_HANDLE_IS_LIST(argv[1]), "induct: app: expected state to be a list");
    REDUCT_ERROR_ASSERT_AT(reduct, argv[2], REDUCT_HANDLE_IS_CALLABLE(argv[2]),
        "induct: app: expected view to be callable");

    reduct_handle_t state = argv[1];
    reduct_handle_t view = argv[2];

    induct_config_t config = {0};
    config.fontWeight = 400.0;
    config.iconColor = INDUCT_PIXEL_WHITE.argb;
    config.iconBackground = INDUCT_PIXEL_TRANSPARENT.argb;
    const reduct_schema_id_t configSchemaId = REDUCT_SCHEMA_NEW(reduct, configSchema);
    reduct_schema_apply(reduct, configSchemaId, argv[0], REDUCT_SCHEMA_APPLY_NORMAL, &config);

    induct_window_flags_t windowFlags = INDUCT_WINDOW_FLAG_NONE;
    if (config.movable)
    {
        windowFlags |= INDUCT_WINDOW_FLAG_MOVABLE;
    }
    if (config.resizable)
    {
        windowFlags |= INDUCT_WINDOW_FLAG_RESIZABLE;
    }

    REDUCT_ERROR_ASSERT(reduct, config.width > 0 && config.height > 0,
        "induct: app: window dimensions must be positive");
    if (config.minWidth < 0 || config.minHeight < 0)
    {
        REDUCT_ERROR_ASSERT(reduct, false, "induct: app: minimum window dimensions must not be negative");
    }
    const int32_t minWidth = config.minWidth >= 1 ? config.minWidth : 1;
    const int32_t minHeight = config.minHeight >= 1 ? config.minHeight : 1;
    const int32_t initialWidth = config.width < minWidth ? minWidth : config.width;
    const int32_t initialHeight = config.height < minHeight ? minHeight : config.height;

    induct_window_t* window = NULL;
    induct_renderer_t* renderer = NULL;
    induct_texture_t texture = INDUCT_TEXTURE_INVALID;
    int32_t textureWidth = initialWidth;
    int32_t textureHeight = initialHeight;
    induct_widget_t* root = NULL;

    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        window = induct_window_new(reduct, config.title, initialWidth, initialHeight, config.minWidth, config.minHeight,
            windowFlags);
        induct_active_window = window;
        renderer = induct_renderer_new(window, config.renderer);

        if (config.font[0] != '\0')
        {
            induct_renderer_set_default_font(renderer, config.font);
        }
        induct_renderer_set_default_font_weight(renderer, config.fontWeight);

        induct_app_apply_icon(renderer, window, &config);
        texture = induct_renderer_create_texture(renderer, (uint32_t)initialWidth, (uint32_t)initialHeight, NULL);

        while (!induct_window_should_close(window))
        {
            uint64_t timeout = INDUCT_NSEC_PER_SEC;
            if ((induct_widget_dirty(root) & INDUCT_DIRTY_RENDER) != 0)
            {
                timeout = INDUCT_ANIMATION_FRAME_INTERVAL;
            }
            else
            {
                uint64_t deadline = induct_widget_deadline(root);
                if (deadline != 0)
                {
                    uint64_t now = induct_window_now(window);
                    timeout = (deadline > now) ? deadline - now : 0;
                    if (timeout > INDUCT_ANIMATION_FRAME_INTERVAL)
                    {
                        timeout = INDUCT_ANIMATION_FRAME_INTERVAL;
                    }
                }
            }

            induct_window_poll_events(window, timeout);

            size_t eventCount = 0;
            const induct_window_event_t* events = induct_window_get_events(window, &eventCount);

            induct_window_input_t input;
            induct_window_get_input(window, &input);
            induct_view_input(reduct, root, &input);

            uint64_t now = induct_window_now(window);

            state = induct_view_dispatch(reduct, root, events, eventCount, state, now);

            if (!induct_view_call(reduct, view, state, now, &root))
            {
                continue;
            }

            induct_window_set_cursor(window, induct_view_cursor(root));

            int32_t windowWidth;
            int32_t windowHeight;
            induct_window_get_size(window, &windowWidth, &windowHeight);

            if (windowWidth > 0 && windowHeight > 0 &&
                (windowWidth != textureWidth || windowHeight != textureHeight))
            {
                induct_renderer_destroy_texture(renderer, texture);
                texture = induct_renderer_create_texture(renderer, (uint32_t)windowWidth, (uint32_t)windowHeight, NULL);
                textureWidth = windowWidth;
                textureHeight = windowHeight;
            }

            induct_widget_advance(root, now);

            induct_format_layout(renderer, root, (double)windowWidth, (double)windowHeight, now);

            induct_renderer_begin_frame(renderer);

            induct_renderer_push_target(renderer, texture);

            induct_renderer_draw_widget(renderer, root, now);

            induct_renderer_pop_target(renderer);

            induct_renderer_blit_to_window(renderer, texture, INDUCT_RECT(0, 0, textureWidth, textureHeight),
                INDUCT_RECT(0, 0, windowWidth, windowHeight));

            induct_renderer_end_frame(renderer);
        }
    }

    if (induct_active_window == window)
    {
        induct_active_window = NULL;
    }

    induct_widget_free(root);
    if (renderer != NULL)
    {
        induct_renderer_destroy_texture(renderer, texture);
        induct_renderer_free(renderer);
    }
    if (window != NULL)
    {
        induct_window_free(window);
    }

    if (!REDUCT_ERROR_SUCCESS(&error))
    {
        REDUCT_ERROR_RETHROW(reduct, &error);
    }

    return REDUCT_HANDLE_NONE();
}

static reduct_handle_t induct_window_action_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv,
    const char* name, void (*action)(induct_window_t*))
{
    REDUCT_ERROR_ASSERT(reduct, argc <= 1, "induct: %s: expected at most 1 argument", name);
    REDUCT_ERROR_ASSERT(reduct, induct_active_window != NULL, "induct: %s: no active window", name);
    action(induct_active_window);
    return argc == 1 ? argv[0] : REDUCT_HANDLE_NONE();
}

static reduct_handle_t induct_window_query_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv,
    const char* name, bool (*query)(induct_window_t*))
{
    REDUCT_UNUSED(argv);
    REDUCT_ERROR_ASSERT(reduct, argc == 0, "induct: %s: expected no arguments", name);
    REDUCT_ERROR_ASSERT(reduct, induct_active_window != NULL, "induct: %s: no active window", name);
    return REDUCT_HANDLE_FROM_BOOL(query(induct_active_window));
}

static reduct_handle_t induct_window_minimize_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    return induct_window_action_native(reduct, argc, argv, "window-minimize", induct_window_minimize);
}

static reduct_handle_t induct_window_toggle_maximize_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    return induct_window_action_native(reduct, argc, argv, "window-toggle-maximize", induct_window_toggle_maximize);
}

static reduct_handle_t induct_window_begin_move_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    return induct_window_action_native(reduct, argc, argv, "window-begin-move", induct_window_begin_move);
}

static reduct_handle_t induct_window_close_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    return induct_window_action_native(reduct, argc, argv, "window-close", induct_window_close);
}

static reduct_handle_t induct_window_is_focused_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    return induct_window_query_native(reduct, argc, argv, "window-is-focused", induct_window_is_focused);
}

static reduct_handle_t induct_window_is_maximized_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    return induct_window_query_native(reduct, argc, argv, "window-is-maximized", induct_window_is_maximized);
}

static reduct_handle_t induct_utf8_backspace(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    REDUCT_ERROR_ASSERT(reduct, argc == 1, "induct: utf8-backspace: expected 1 argument");
    REDUCT_ERROR_ASSERT_AT(reduct, argv[0], REDUCT_HANDLE_IS_STRING(argv[0]),
        "induct: utf8-backspace: expected a string");

    const reduct_string_t* source = REDUCT_HANDLE_TO_STRING(argv[0]);
    const size_t resultLength = induct_utf8_prev(source->chars, source->length, source->length);

    reduct_string_t* result = reduct_string_lookup(reduct, source->chars, resultLength,
        REDUCT_STRING_LOOKUP_QUOTED | REDUCT_STRING_LOOKUP_DECODED);

    return REDUCT_HANDLE_FROM_STRING(result);
}

REDUCT_MODULE_EXPORT reduct_handle_t reduct_module_init(reduct_t* reduct)
{
#ifdef INDUCT_TESTING
    induct_test_run(reduct);
#endif

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 10,
        "app", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_app),
        "paint", induct_painters_init(reduct),
        "key-code", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_key_code),
        "utf8-backspace", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_utf8_backspace),
        "window-minimize", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_window_minimize_native),
        "window-toggle-maximize", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_window_toggle_maximize_native),
        "window-begin-move", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_window_begin_move_native),
        "window-close", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_window_close_native),
        "window-is-focused", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_window_is_focused_native),
        "window-is-maximized", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_window_is_maximized_native));
}
