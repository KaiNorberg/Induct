#include <induct/renderer.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

#define INDUCT_RENDERER_MAX_BACKEND 8

static induct_renderer_backend_t backends[INDUCT_RENDERER_MAX_BACKEND];
static uint32_t backendCount = 0;

void induct_renderer_register(induct_renderer_backend_t* backend)
{
    if (backendCount >= 8)
    {
        abort();
    }

    backends[backendCount++] = *backend;
}

induct_success_t induct_renderer_new(const char* name, induct_window_t* window, induct_renderer_t** out, induct_error_t* error)
{
    for (uint32_t i = 0; i < backendCount; i++)
    {
        if (strcmp(backends[i].name, name) == 0)
        {
            return backends[i].create_instance(&backends[i], window, out, error);
        }
    }

    INDUCT_ERROR(error, EINVAL, "renderer backend not found");
    return false;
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