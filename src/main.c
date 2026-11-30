#include <stdint.h>

#include "memory/arena_allocator.h"

#define BUFFER_DEMO_LENGTH (8U)

int main(void)
{
    uint8_t arena_buffer[BUFFER_DEMO_LENGTH] = { 0 };
    arena_t arena                            = { 0U };

    arena_init(&arena, arena_buffer, BUFFER_DEMO_LENGTH);
    (void)arena_alloc(NULL, 0U);
    (void)arena_resize(NULL, NULL, 0U, 0U);
    arena_free(NULL, NULL);
    arena_free_all(&arena);
    return 0;
}
