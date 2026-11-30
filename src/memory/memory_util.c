#include "memory/memory_util.h"

bool is_power_of_two(size_t value)
{
    return (value != 0U) && ((value & (value - 1U)) == 0U);
}