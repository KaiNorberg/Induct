#include <induct/paint.h>

#include <assert.h>
#include <stddef.h>

static induct_paint_t* inductPaintCurrent = NULL;

const induct_paint_t* induct_paint_current(void)
{
    return inductPaintCurrent;
}

void induct_paint_request_frame(void)
{
    if (inductPaintCurrent != NULL)
    {
        inductPaintCurrent->request = true;
    }
}

induct_paint_t* induct_paint_enter(induct_paint_t* paint)
{
    assert(paint != NULL);

    induct_paint_t* previous = inductPaintCurrent;
    inductPaintCurrent = paint;

    return previous;
}

void induct_paint_leave(induct_paint_t* previous)
{
    inductPaintCurrent = previous;
}
