#include "memory/arena_allocator.h"

#include <assert.h>
#include <string.h>

#include "memory/memory_util.h"

static uintptr_t align_forward(uintptr_t address, size_t alignment)
{
    uintptr_t new_address = 0U;
    uintptr_t align       = 0U;
    uintptr_t modulo      = 0U;

    assert(is_power_of_two(alignment));

    new_address = address;
    align       = (uintptr_t)alignment;
    // like (new_address % align) but 'align' is a power of 2 and it's faster
    modulo      = new_address & (align - 1U);

    if (modulo != 0U)
    {
        new_address += align - modulo;
    }

    return new_address;
}

void arena_init(arena_t* p_arena, void* p_backing_buffer,
    size_t backing_buffer_length)
{
    if ((p_arena == NULL) || (p_backing_buffer == NULL))
    {
        return;
    }

    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.5 */
    p_arena->p_buffer        = (uint8_t*)p_backing_buffer;
    p_arena->buffer_length   = backing_buffer_length;
    p_arena->previous_offset = 0U;
    p_arena->current_offset  = 0U;
}

void* arena_alloc_align(arena_t* p_arena, size_t size, size_t alignment)
{
    if (p_arena == NULL)
    {
        return NULL;
    }

    uintptr_t current_address = 0U;
    uintptr_t new_address     = 0U;
    uintptr_t new_offset      = 0U;

    assert(is_power_of_two(alignment));

    current_address =
        /* Address arithmetic must be computed on the absolute address. */
        /* cppcheck-suppress misra-c2012-11.4 */
        (uintptr_t)p_arena->p_buffer + (uintptr_t)p_arena->current_offset;
    new_address = align_forward(current_address, alignment);
    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.4 */
    new_offset  = new_address - (uintptr_t)p_arena->p_buffer;

    if ((new_offset + size) <= p_arena->buffer_length)
    {
        void* p_allocation       = &p_arena->p_buffer[new_offset];
        p_arena->previous_offset = new_offset;
        p_arena->current_offset  = new_offset + size;

        (void)memset(p_allocation, 0, size);
        return p_allocation;
    }

    return NULL;
}

void* arena_alloc(arena_t* p_arena, size_t size)
{
    return arena_alloc_align(p_arena, size, DEFAULT_ALIGNMENT);
}

void* arena_resize_align(arena_t* p_arena, void* p_old_memory, size_t old_size,
    size_t new_size, size_t alignment)
{
    if (p_arena == NULL)
    {
        return NULL;
    }

    assert(is_power_of_two(alignment));

    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.4 */
    uintptr_t arena_start            = (uintptr_t)p_arena->p_buffer;
    uintptr_t arena_current_address  = arena_start + p_arena->current_offset;
    uintptr_t arena_end              = arena_start + p_arena->buffer_length;
    uintptr_t arena_previous_address = arena_start + p_arena->previous_offset;
    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.6 */
    uintptr_t old_address            = (uintptr_t)p_old_memory;

    if ((p_old_memory == NULL) || (old_size == 0U))
    {
        return arena_alloc_align(p_arena, new_size, alignment);
    }
    else if ((old_address >= arena_start) &&
        (old_address < arena_current_address))
    {
        if ((old_address == arena_previous_address) &&
            ((old_address & (alignment - 1U)) == 0U))
        {
            if (new_size <= (arena_end - arena_previous_address))
            {
                if (new_size > old_size)
                {
                    void* p_clear_address =
                        &p_arena->p_buffer[p_arena->current_offset];
                    (void)memset(p_clear_address, 0, new_size - old_size);
                }
                p_arena->current_offset = p_arena->previous_offset + new_size;
                return p_old_memory;
            }

            return NULL;
        }
        else if ((new_size <= old_size) &&
            ((old_address & (alignment - 1U)) == 0U))
        {
            return p_old_memory;
        }
        else
        {
            void* p_new_memory =
                arena_alloc_align(p_arena, new_size, alignment);
            if (p_new_memory != NULL)
            {
                size_t copy_size = (old_size < new_size) ? old_size : new_size;
                (void)memmove(p_new_memory, p_old_memory, copy_size);
                return p_new_memory;
            }

            return NULL;
        }
    }
    else
    {
        return NULL;
    }
}

void* arena_resize(arena_t* p_arena, void* p_old_memory, size_t old_size,
    size_t new_size)
{
    return arena_resize_align(p_arena, p_old_memory, old_size, new_size,
        DEFAULT_ALIGNMENT);
}

void arena_free(arena_t* p_arena, void* pointer)
{
    (void)p_arena;
    (void)pointer;
    // Does nothing
}

void arena_free_all(arena_t* p_arena)
{
    if (p_arena != NULL)
    {
        p_arena->previous_offset = 0;
        p_arena->current_offset  = 0;
    }
}