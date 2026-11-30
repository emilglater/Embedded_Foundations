#ifndef MEMORY_UTIL_H
#define MEMORY_UTIL_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief   Check if a value if a power of 2.
 * @param   value The value we check.
 * @returns A bool indicating if the value is a power of 2.
 * @retval  true    The value is a power of 2.
 * @retval  false   The value is not a power of 2.
 */
bool is_power_of_two(size_t value);

#endif