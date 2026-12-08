/*******************************************************************************
 * @file
 * @ingroup memory
 * @brief Helpers shared by the memory allocators.
 ******************************************************************************/
#ifndef MEMORY_MEMORY_UTIL_H
#define MEMORY_MEMORY_UTIL_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief   Operations required by various functions that deal with memory.
 * @defgroup    memory_memory_util Memory Utility
 * @ingroup memory
 * @since   0.1.0
 * @version 0.1.0
 * @{
 */

/**
 * @brief   Alignment used by allocators.
 */
#define DEFAULT_ALIGNMENT (2U * sizeof(void*))

/**
 * @brief   Check if a value if a power of 2.
 * @param   value The value we check.
 * @returns A bool indicating if the value is a power of 2.
 * @retval  true    The value is a power of 2.
 * @retval  false   The value is not a power of 2.
 */
bool is_power_of_two(size_t value);

/** @} */
#endif