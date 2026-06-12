#include <induct/widget.h>
#include <reduct/handle.h>
#include <reduct/reduct.h>

#include <induct/error.h>
#include <induct/renderer.h>
#include <induct/window.h>
#include <reduct/schema.h>

#define INDUCT_CONFIG_MAX_STRING 256

typedef struct
{
    char surface[INDUCT_CONFIG_MAX_STRING];
    char renderer[INDUCT_CONFIG_MAX_STRING];
    char title[INDUCT_CONFIG_MAX_STRING];
    int32_t width;
    int32_t height;
} induct_config_t;

static reduct_schema_id_t configSchemaId;

static reduct_handle_t induct_app(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    REDUCT_ERROR_ASSERT(reduct, argc == 3, "induct: app: expected 3 arguments");
    REDUCT_ERROR_ASSERT(reduct, REDUCT_HANDLE_IS_LIST(argv[0]), "induct: app: expected config to be a list");
    REDUCT_ERROR_ASSERT(reduct, REDUCT_HANDLE_IS_LIST(argv[1]), "induct: app: expected state to be a list");
    REDUCT_ERROR_ASSERT(reduct, REDUCT_HANDLE_IS_CLOSURE(argv[2]), "induct: app: expected view to be a lambda");

    induct_config_t config = {0};
    reduct_schema_apply(reduct, configSchemaId, argv[0], &config);

    induct_error_t error;
    induct_window_t* window = NULL;
    if (!induct_window_new(config.title, config.width, config.height, &window, &error))
    {
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    induct_renderer_t* renderer = NULL;
    if (!induct_renderer_new(config.renderer, window, &renderer, &error))
    {
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    induct_texture_t texture;
    if (!induct_renderer_create_texture(renderer, config.width, config.height, NULL, &texture, &error))
    {
        induct_renderer_free(renderer);
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    if (!induct_renderer_begin_frame(renderer, &error))
    {
        induct_renderer_free(renderer);
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    if (!induct_renderer_push_target(renderer, texture, &error))
    {
        induct_renderer_free(renderer);
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    if (!induct_renderer_draw_rect(renderer, INDUCT_RECT(0, 0, config.width, config.height),
            INDUCT_PIXEL(0x00, 0x00, 0x00, 0x00), &error))
    {
        induct_renderer_pop_target(renderer);
        induct_renderer_free(renderer);
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    induct_box_t box = {.borderColorLeft = INDUCT_PIXEL(0xFF, 0x00, 0xFF, 0x00),
        .borderColorTop = INDUCT_PIXEL(0xFF, 0x00, 0xFF, 0x00),
        .borderColorRight = INDUCT_PIXEL(0xFF, 0x00, 0xFF, 0x00),
        .borderColorBottom = INDUCT_PIXEL(0xFF, 0x00, 0xFF, 0x00),
        .borderWidthLeft = 10,
        .borderWidthTop = 10,
        .borderWidthRight = 10,
        .borderWidthBottom = 10,
        .borderRadiusTopLeft = 20,
        .borderRadiusTopRight = 20,
        .borderRadiusBottomRight = 20,
        .borderRadiusBottomLeft = 20,
        .background = INDUCT_PIXEL(0xFF, 0xFF, 0x00, 0x00)};

    if (!induct_renderer_draw_box(renderer, INDUCT_RECT(100, 100, 150, 150), &box, &error))
    {
        induct_renderer_pop_target(renderer);
        induct_renderer_free(renderer);
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    induct_renderer_pop_target(renderer);

    if (!induct_renderer_blit_to_window(renderer, texture, INDUCT_RECT(0, 0, config.width, config.height),
            INDUCT_RECT(0, 0, config.width, config.height), &error))
    {
        induct_renderer_pop_target(renderer);
        induct_renderer_free(renderer);
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    if (!induct_renderer_end_frame(renderer, &error))
    {
        induct_renderer_free(renderer);
        induct_window_free(window);
        REDUCT_ERROR_THROW(reduct, "induct: %s", error.message);
    }

    induct_window_run(window, &error);

    induct_renderer_free(renderer);
    induct_window_free(window);

    return REDUCT_HANDLE_NIL(reduct);
}

reduct_handle_t reduct_module_init(reduct_t* reduct)
{
    configSchemaId = reduct_schema_new(reduct, 5, REDUCT_SCHEMA_FIELD("surface", induct_config_t, surface, STRING),
        REDUCT_SCHEMA_FIELD("renderer", induct_config_t, renderer, STRING),
        REDUCT_SCHEMA_FIELD("title", induct_config_t, title, STRING),
        REDUCT_SCHEMA_FIELD("width", induct_config_t, width, INT),
        REDUCT_SCHEMA_FIELD("height", induct_config_t, height, INT));

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 1, "app", REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_app));
}
