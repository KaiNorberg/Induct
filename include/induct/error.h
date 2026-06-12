#ifndef INDUCT_ERROR_H
#define INDUCT_ERROR_H 1

#include <stdbool.h>
#include <stdio.h>

/**
 * @file error.h
 * @brief Error handling
 * @defgroup error Error
 *
 * @{
 */

#define INDUCT_ERROR_MAX_MESSAGE 124 ///< The maximum length of an errors message.

/**
 * @brief Error structure.
 * @struct induct_error_t
 */
typedef struct
{
    int code;                               ///< A `errno` code.
    char message[INDUCT_ERROR_MAX_MESSAGE]; ///< A string message describing the error.
} induct_error_t;

typedef bool induct_success_t; ///< A boolean type indicating if a function failed or not.

/**
 * @brief Set an error's code and message.
 *
 * @param error The error structure to set.
 * @param errnoCode The error code.
 * @param ... The format string and arguments for the error message.
 */
#define INDUCT_ERROR(error, errnoCode, ...) \
    do \
    { \
        if (error) \
        { \
            error->code = errnoCode; \
            snprintf(error->message, (size_t)INDUCT_ERROR_MAX_MESSAGE, __VA_ARGS__); \
        } \
    } while (0)

/** @} */

#endif