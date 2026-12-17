#include <induct/defs.h>
#include <induct/format.h>
#include <induct/renderer.h>
#include <induct/view.h>
#include <induct/widget.h>
#include <induct/window.h>
#include <reduct/handle.h>
#include <reduct/reduct.h>
#include <reduct/schema.h>

#ifdef INDUCT_TESTING
#include "test.h"
#endif

#define INDUCT_CONFIG_MAX_STRING 256

#define INDUCT_ANIMATION_FRAME_INTERVAL (INDUCT_NSEC_PER_SEC / 60)

typedef struct
{
    char surface[INDUCT_CONFIG_MAX_STRING];
    char renderer[INDUCT_CONFIG_MAX_STRING];
    char title[INDUCT_CONFIG_MAX_STRING];
    char font[INDUCT_CONFIG_MAX_STRING];
    int32_t width;
    int32_t height;
} induct_config_t;

static const reduct_schema_t configSchema[] = {
    REDUCT_SCHEMA_FIELD(induct_config_t, "surface", surface, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "renderer", renderer, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "title", title, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "font", font, CSTR),
    REDUCT_SCHEMA_FIELD(induct_config_t, "width", width, INT),
    REDUCT_SCHEMA_FIELD(induct_config_t, "height", height, INT),
};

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
    const reduct_schema_id_t configSchemaId = REDUCT_SCHEMA_NEW(reduct, configSchema);
    reduct_schema_apply(reduct, configSchemaId, argv[0], REDUCT_SCHEMA_APPLY_NORMAL, &config);

    induct_window_t* window = NULL;
    induct_renderer_t* renderer = NULL;
    induct_texture_t texture = INDUCT_TEXTURE_INVALID;
    induct_widget_t* root = NULL;

    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        window = induct_window_new(reduct, config.title, config.width, config.height);
        renderer = induct_renderer_new(window, config.renderer);
        texture = induct_renderer_create_texture(renderer, config.width, config.height, NULL);

        if (config.font[0] != '\0')
        {
            induct_renderer_set_default_font(renderer, config.font);
        }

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
            uint64_t start = now; ///< @todo Remove FPS debug logging for release.

            state = induct_view_dispatch(reduct, root, events, eventCount, state, now);

            if (!induct_view_call(reduct, view, state, now, &root))
            {
                continue;
            }

            const induct_cursor_t cursor = induct_view_cursor(root);
            induct_window_set_cursor(window, &cursor);

            int32_t windowWidth;
            int32_t windowHeight;
            induct_window_get_size(window, &windowWidth, &windowHeight);

            induct_widget_advance(root, now);

            induct_format_layout(renderer, root, (double)windowWidth, (double)windowHeight, now);

            induct_renderer_begin_frame(renderer);

            induct_renderer_push_target(renderer, texture);

            induct_renderer_draw_widget(renderer, root, now);

            induct_renderer_pop_target(renderer);

            induct_renderer_blit_to_window(renderer, texture, INDUCT_RECT(0, 0, config.width, config.height),
                INDUCT_RECT(0, 0, config.width, config.height));

            induct_renderer_end_frame(renderer);

            uint64_t end = induct_window_now(window);
            double frameTime = (double)(end - start) / (double)INDUCT_NSEC_PER_SEC;
            printf("new frame, effective fps=%d\n", frameTime > 0.0 ? (int)(1.0 / frameTime) : 0);
        }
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

REDUCT_MODULE_EXPORT reduct_handle_t reduct_module_init(reduct_t* reduct)
{
#ifdef INDUCT_TESTING
    induct_test_run(reduct);
#endif

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 1, "app", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_app));
}
