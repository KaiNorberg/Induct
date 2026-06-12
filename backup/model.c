#include <errno.h>

#include <induct/error.h>
#include <induct/widget.h>
#include <induct/model.h>

#include <reduct/error.h>
#include <reduct/gc.h>
#include <reduct/atom.h>
#include <reduct/eval.h>
#include <reduct/schema.h>

void induct_model_init(induct_model_t* model, reduct_t* reduct)
{
    model->reduct = reduct;
    model->root = calloc(1, sizeof(induct_widget_t));
    REDUCT_ERROR_ASSERT(reduct, model->root != NULL, "out of memory");

    reduct_error_t reductError = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &reductError)
    {
        model->schema = induct_widget_register_schema(reduct);
    
        model->flexStart = reduct_atom_lookup(reduct, "flex-start", 10, REDUCT_ATOM_LOOKUP_QUOTED);
        model->flexEnd = reduct_atom_lookup(reduct, "flex-end", 8, REDUCT_ATOM_LOOKUP_QUOTED);
        model->center = reduct_atom_lookup(reduct, "center", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        model->baseline = reduct_atom_lookup(reduct, "baseline", 8, REDUCT_ATOM_LOOKUP_QUOTED);
        model->spaceBetween = reduct_atom_lookup(reduct, "space-between", 13, REDUCT_ATOM_LOOKUP_QUOTED);
        model->spaceAround = reduct_atom_lookup(reduct, "space-around", 12, REDUCT_ATOM_LOOKUP_QUOTED);
        model->stretch = reduct_atom_lookup(reduct, "stretch", 7, REDUCT_ATOM_LOOKUP_QUOTED);
        model->row = reduct_atom_lookup(reduct, "row", 3, REDUCT_ATOM_LOOKUP_QUOTED);
        model->rowReverse = reduct_atom_lookup(reduct, "row-reverse", 11, REDUCT_ATOM_LOOKUP_QUOTED);
        model->column = reduct_atom_lookup(reduct, "column", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        model->columnReverse = reduct_atom_lookup(reduct, "column-reverse", 14, REDUCT_ATOM_LOOKUP_QUOTED);
        model->wrap = reduct_atom_lookup(reduct, "wrap", 4, REDUCT_ATOM_LOOKUP_QUOTED);
        model->nowrap = reduct_atom_lookup(reduct, "nowrap", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        model->wrapReverse = reduct_atom_lookup(reduct, "wrap-reverse", 12, REDUCT_ATOM_LOOKUP_QUOTED);
        
        reduct_atom_retain(model->reduct, model->flexStart);
        reduct_atom_retain(model->reduct, model->flexEnd);
        reduct_atom_retain(model->reduct, model->center);
        reduct_atom_retain(model->reduct, model->baseline);
        reduct_atom_retain(model->reduct, model->spaceBetween);
        reduct_atom_retain(model->reduct, model->spaceAround);
        reduct_atom_retain(model->reduct, model->stretch);
        reduct_atom_retain(model->reduct, model->row);
        reduct_atom_retain(model->reduct, model->rowReverse);
        reduct_atom_retain(model->reduct, model->column);
        reduct_atom_retain(model->reduct, model->columnReverse);
        reduct_atom_retain(model->reduct, model->wrap);
        reduct_atom_retain(model->reduct, model->nowrap);
        reduct_atom_retain(model->reduct, model->wrapReverse);
    }

    if (!REDUCT_ERROR_SUCCESS(&reductError))
    {
        free(model->root);
        REDUCT_ERROR_RETHROW(reduct, &reductError);
    }
}

static inline induct_success_t induct_model_parse_widget(induct_model_t* model, induct_widget_t* widget, reduct_handle_t handle)
{

}

void induct_model_update_widget(induct_model_t* model, induct_widget_t* widget, reduct_handle_t newWidgetHandle)
{
    induct_widget_raw_t newWidgetRaw = INDUCT_WIDGET_RAW_DEFAULTS(model->reduct);
    if (!reduct_schema_apply(model->reduct, model->schema, &newWidgetHandle, &newWidgetRaw))
    {
        REDUCT_ERROR_RUNTIME(model->reduct, "induct: failed to apply widget schema: %s", model->reduct->error->message);
    }

    bool hasChanged = false;
}

induct_success_t induct_model_update(induct_model_t* model, reduct_handle_t view, reduct_handle_t state, induct_error_t* error)
{
    assert(model != NULL);

    reduct_handle_t newModel = reduct_eval_call(model->reduct, view, 1, &state);
    induct_model_update_widget(model, model->root, newModel);
}