#include <reduct/reduct.h>

#include <induct/platform.h>
#include <induct/renderer.h>
#include <induct/error.h>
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
    REDUCT_ERROR_RUNTIME_ASSERT(reduct, argc == 3, "induct: render: expected 3 arguments");
    REDUCT_ERROR_RUNTIME_ASSERT(reduct, REDUCT_HANDLE_IS_LIST(&argv[0]), "induct: render: expected config to be a list");
    REDUCT_ERROR_RUNTIME_ASSERT(reduct, REDUCT_HANDLE_IS_LIST(&argv[1]), "induct: render: expected state to be a list");
    REDUCT_ERROR_RUNTIME_ASSERT(reduct, REDUCT_HANDLE_IS_CLOSURE(&argv[2]), "induct: render: expected view to be a lambda");

    induct_config_t config = {0};
    if (!reduct_schema_apply(reduct, configSchemaId, &argv[0], &config))
    {
        REDUCT_ERROR_RUNTIME(reduct, "induct: %s", reduct->error->message);
    }

    induct_error_t error;
    induct_window_t* window = NULL;
    if (!induct_window_new(config.title, config.width, config.height, &window, &error))
    {
        REDUCT_ERROR_RUNTIME(reduct, "induct: %s", error.message);
    }

    induct_renderer_t* renderer = NULL;
    if (!induct_renderer_new("software", window, &renderer, &error))
    {
        induct_window_free(window);
        REDUCT_ERROR_RUNTIME(reduct, "induct: %s", error.message);
    }

    induct_window_run(window, &error);

    induct_renderer_free(renderer);
    induct_window_free(window);

    return reduct_handle_nil(reduct);
}

reduct_handle_t reduct_module_init(reduct_t* reduct)
{
    configSchemaId = reduct_schema_new(reduct, 5,
        REDUCT_SCHEMA_FIELD("surface", induct_config_t, surface, STRING),
        REDUCT_SCHEMA_FIELD("renderer", induct_config_t, renderer, STRING),
        REDUCT_SCHEMA_FIELD("title", induct_config_t, title, STRING),
        REDUCT_SCHEMA_FIELD("width", induct_config_t, width, INT),
        REDUCT_SCHEMA_FIELD("height", induct_config_t, height, INT)
    );
    
    return REDUCT_HANDLE_ALIST(reduct, 1,
        "app", REDUCT_HANDLE_NATIVE(reduct, induct_app)
    );
}