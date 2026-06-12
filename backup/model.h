#include "induct/error.h"
#ifndef INDUCT_MODEL_H
#define INDUCT_MODEL_H 1

#include "widget.h"

#include <reduct/handle.h>

/**
 * @file model.h
 * @brief Widget tree model
 * @defgroup model Model
 *
 * @{
 */

/**
 * @brief Widget tree model structure.
 * @struct induct_model_t
 */
typedef struct
{
    reduct_t* reduct;
    induct_widget_t* root;
    reduct_schema_id_t schema;
    reduct_atom_t* flexStart;
    reduct_atom_t* flexEnd;
    reduct_atom_t* center;
    reduct_atom_t* baseline;
    reduct_atom_t* spaceBetween;
    reduct_atom_t* spaceAround;
    reduct_atom_t* stretch;
    reduct_atom_t* row;
    reduct_atom_t* rowReverse;
    reduct_atom_t* column;
    reduct_atom_t* columnReverse;
    reduct_atom_t* nowrap;
    reduct_atom_t* wrap;
    reduct_atom_t* wrapReverse;
} induct_model_t;

/**
 * @brief Initialize a widget tree model.
 * 
 * @param model The model structure to initialize.
 * @param reduct The Reduct structure.
 */
void induct_model_init(induct_model_t* model, reduct_t* reduct);

/**
 * @brief Deinitialize a widget tree model.
 *
 * @param model The model structure to deinitialize.
 */
void induct_mode_deinit(induct_model_t* model);

/**
 * @brief Update a widget tree to align with the result of a view function.
 *
 * Widgets within the tree will be marked as `INDUCT_WIDGET_FLAG_INVALID` if their properties have changed or if they are newly created.
 * 
 * @param model The model to update.
 * @param view The handle to the view function.
 * @param state The state to pass to the view function.
 */
void induct_model_update(induct_model_t* model, reduct_handle_t view, reduct_handle_t state);

/** @} */

#endif
