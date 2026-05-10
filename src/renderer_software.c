#include "induct/pixel.h"
#include "induct/rect.h"
#include "induct/region.h"
#include "induct/platform.h"
#include "induct/renderer.h"
#include "induct/error.h"

#include <stdint.h>
#include <errno.h>
#include <reduct/reduct.h>

typedef struct induct_renderer_software
{
    induct_renderer_t base; 
    induct_pixel_t* framebuffer;
    uint32_t width;
    uint32_t height;
} induct_renderer_software_t;

static inline induct_success_t induct_renderer_software_create_instance(struct induct_renderer_backend* backend, induct_window_t* window, struct induct_renderer** out, induct_error_t* error)
{
    REDUCT_UNUSED(backend);

    assert(window != NULL);
    assert(out != NULL);

    induct_renderer_software_t* renderer = malloc(sizeof(induct_renderer_software_t));
    if (renderer == NULL)
    {
        INDUCT_ERROR(error, ENOMEM, "Out of memory");
        return false;
    }

    int32_t width, height;
    if (!induct_window_get_size(window, &width, &height, error))
    {
        free(renderer);
        return false;
    }

    renderer->width = (uint32_t)width;
    renderer->height = (uint32_t)height;
    renderer->framebuffer = (induct_pixel_t*)malloc(sizeof(induct_pixel_t) * renderer->width * renderer->height);

    if (renderer->framebuffer == NULL)
    {
        free(renderer);
        INDUCT_ERROR(error, ENOMEM, "Out of memory");
        return false;
    }

    *out = (induct_renderer_t*)renderer;
    return true;
}

static induct_renderer_backend_t softwareBackend ={
    .name = "software",
    .create_instance = induct_renderer_software_create_instance,
};

__attribute__((constructor)) static void induct_renderer_software_init()
{
    induct_renderer_register(&softwareBackend);
}