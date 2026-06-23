#include <induct/renderer.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define INDUCT_RENDERER_MAX_BACKEND 8

static induct_renderer_backend_t backends[INDUCT_RENDERER_MAX_BACKEND];
static uint32_t backendCount = 0;

void induct_renderer_register(induct_renderer_backend_t* backend)
{
    if (backendCount >= INDUCT_RENDERER_MAX_BACKEND)
    {
        printf("maximum backend count reached");
        abort();
    }

    backends[backendCount++] = *backend;
}

induct_renderer_t* induct_renderer_new(induct_window_t* window, const char* name)
{
    for (uint32_t i = 0; i < backendCount; i++)
    {
        if (strcmp(backends[i].name, name) == 0)
        {
            return backends[i].create_instance(window, &backends[i]);
        }
    }

    REDUCT_ERROR_THROW(induct_window_get_reduct(window), "renderer backend not found");
}

void induct_renderer_free(induct_renderer_t* renderer)
{
    for (uint32_t i = 0; i < backendCount; i++)
    {
        if (renderer->backend == &backends[i])
        {
            backends[i].destroy_instance(renderer);
            return;
        }
    }

    free(renderer);
}