#pragma once

#include <reduct/reduct.h>

/**
 * @file painters.h
 * @brief Built-in widget painters.
 *
 * Registers the schemas of the built-in painters and returns the `paint` association list that
 * the Induct module exports alongside `app`.
 *
 * @param reduct Pointer to the Reduct structure.
 * @return Handle to the association list of built-in painters.
 */
reduct_handle_t induct_painters_init(reduct_t* reduct);
