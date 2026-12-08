#include <stdint.h>

#include "memory/arena_allocator.h"
#include "memory/stack_allocator.h"

#define BUFFER_DEMO_LENGTH (8U)

int main(void)
{
    uint8_t buffer[BUFFER_DEMO_LENGTH] = { 0 };
    arena_t arena                      = { 0 };

    arena_init(&arena, buffer, BUFFER_DEMO_LENGTH);
    (void)arena_alloc(NULL, 0U);
    (void)arena_resize(NULL, NULL, 0U, 0U);
    arena_free(NULL, NULL);
    arena_free_all(&arena);

    stack_t stack = { 0 };

    stack_init(&stack, buffer, BUFFER_DEMO_LENGTH);
    (void)stack_alloc(NULL, 0U);
    (void)stack_resize(NULL, NULL, 0U, 0U);
    stack_free(NULL, NULL);
    stack_free_all(&stack);
    return 0;
}
