#include "memory/stack_allocator.h"

#include <assert.h>
#include <string.h>

#include "memory/memory_util.h"

static size_t calc_padding_with_header(uintptr_t address, size_t alignment,
    size_t header_size)
{
    uintptr_t align        = 0U;
    uintptr_t modulo       = 0U;
    uintptr_t padding      = 0U;
    uintptr_t needed_space = 0U;

    assert(is_power_of_two(alignment));

    align  = (uintptr_t)alignment;
    modulo = address & (align - 1U);

    if (modulo != 0U)
    {
        padding = align - modulo;
    }

    needed_space = (uintptr_t)header_size;

    if (padding < needed_space)
    {
        needed_space -= padding;

        if ((needed_space & (align - 1U)) != 0U)
        {
            padding += align * (1U + (needed_space / align));
        }
        else
        {
            padding += align * (needed_space / align);
        }
    }

    return (size_t)padding;
}

static void* alloc_align_no_memset(stack_t* p_stack, size_t size,
    size_t alignment)
{
    if (p_stack == NULL)
    {
        return NULL;
    }

    uintptr_t       current_address = 0U;
    uintptr_t       new_address     = 0U;
    size_t          padding         = 0U;
    stack_header_t* p_header        = NULL;

    assert(is_power_of_two(alignment));

    current_address =
        (uintptr_t)p_stack->p_buffer + (uintptr_t)p_stack->current_offset;
    padding = calc_padding_with_header(current_address, alignment,
        sizeof(stack_header_t));
    if ((padding + size) > (p_stack->buffer_length - p_stack->current_offset))
    {
        return NULL;
    }

    new_address = current_address + (uintptr_t)padding;
    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.4 */
    p_header    = (stack_header_t*)(new_address - sizeof(stack_header_t));
    p_header->previous_offset = p_stack->previous_offset;
    p_header->padding         = padding;

    p_stack->previous_offset  = p_stack->current_offset;
    p_stack->current_offset  += padding + size;

    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.6 */
    return (void*)new_address;
}

void stack_init(stack_t* p_stack, void* p_backing_buffer,
    size_t backing_buffer_length)
{
    if ((p_stack == NULL) || (p_backing_buffer == NULL))
    {
        return;
    }

    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.5 */
    p_stack->p_buffer        = (uint8_t*)p_backing_buffer;
    p_stack->buffer_length   = backing_buffer_length;
    p_stack->previous_offset = 0U;
    p_stack->current_offset  = 0U;
}

void* stack_alloc_align(stack_t* p_stack, size_t size, size_t alignment)
{
    void* p_new_address = alloc_align_no_memset(p_stack, size, alignment);

    if (p_new_address != NULL)
    {
        (void)memset(p_new_address, 0, size);
    }
    return p_new_address;
}

void* stack_alloc(stack_t* p_stack, size_t size)
{
    return stack_alloc_align(p_stack, size, DEFAULT_ALIGNMENT);
}

void stack_free(stack_t* p_stack, const void* pointer)
{
    if ((p_stack == NULL) || (pointer == NULL))
    {
        return;
    }

    const stack_header_t* p_header    = NULL;
    uintptr_t             stack_start = (uintptr_t)p_stack->p_buffer;
    uintptr_t stack_end       = stack_start + (uintptr_t)p_stack->buffer_length;
    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.6 */
    uintptr_t address         = (uintptr_t)pointer;
    size_t    previous_offset = 0U;

    if ((address < stack_start) || (address >= stack_end))
    {
        return; // Out of bounds
    }

    if (address >= (stack_start + (uintptr_t)p_stack->current_offset))
    {
        return; // Double free - does nothing
    }

    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.4 */
    p_header = (stack_header_t*)(address - (uintptr_t)(sizeof(stack_header_t)));
    previous_offset =
        (size_t)(address - (uintptr_t)p_header->padding - stack_start);
    if (previous_offset != p_stack->previous_offset)
    {
        return; // Out of order free
    }

    p_stack->current_offset  = p_stack->previous_offset;
    p_stack->previous_offset = p_header->previous_offset;
}

void stack_free_all(stack_t* p_stack)
{
    if (p_stack != NULL)
    {
        p_stack->current_offset  = 0;
        p_stack->previous_offset = 0;
    }
}

void* stack_resize_align(stack_t* p_stack, void* p_old_memory, size_t old_size,
    size_t new_size, size_t alignment)
{
    if (p_stack == NULL)
    {
        return NULL;
    }

    assert(is_power_of_two(alignment));

    uintptr_t stack_start = (uintptr_t)p_stack->p_buffer;
    uintptr_t stack_end   = stack_start + (uintptr_t)p_stack->buffer_length;
    uintptr_t stack_previous_address =
        stack_start + (uintptr_t)p_stack->current_offset - (uintptr_t)old_size;
    /* Address arithmetic must be computed on the absolute address. */
    /* cppcheck-suppress misra-c2012-11.6 */
    uintptr_t old_address = (uintptr_t)p_old_memory;

    if ((p_old_memory == NULL) || (old_size == 0U))
    {
        return stack_alloc_align(p_stack, new_size, alignment);
    }
    else if (old_address == stack_previous_address)
    {
        if (new_size == 0U)
        {
            stack_free(p_stack, p_old_memory);
            return NULL;
        }
        else if ((old_address & (alignment - 1U)) == 0U)
        {
            if (new_size <= (stack_end - stack_previous_address))
            {
                if (new_size > old_size)
                {
                    void* p_clear_address =
                        &p_stack->p_buffer[p_stack->current_offset];
                    (void)memset(p_clear_address, 0, new_size - old_size);
                }

                p_stack->current_offset =
                    p_stack->current_offset - old_size + new_size;
                return p_old_memory;
            }
            else
            {
                return NULL;
            }
        }
        else
        {
            uintptr_t stack_previous_offset_address =
                stack_start + (uintptr_t)p_stack->previous_offset;
            size_t new_padding =
                calc_padding_with_header(stack_previous_offset_address,
                    alignment, sizeof(stack_header_t));
            if ((new_size + new_padding) <=
                (stack_end - stack_previous_offset_address))
            {
                uintptr_t p_new_memory =
                    stack_previous_offset_address + new_padding;
                size_t copy_size = (new_size < old_size) ? new_size : old_size;
                /* Address arithmetic must be computed on absolute address. */
                /* cppcheck-suppress misra-c2012-11.6 */
                (void)memmove((void*)p_new_memory, p_old_memory, copy_size);
                stack_free(p_stack, p_old_memory);
                /* Address arithmetic must be computed on absolute address. */
                /* cppcheck-suppress misra-c2012-11.6 */
                p_new_memory = (uintptr_t)alloc_align_no_memset(p_stack,
                    new_size, alignment);

                if (new_size > old_size)
                {
                    size_t    reset_size    = new_size - old_size;
                    uintptr_t reset_address = stack_start +
                        (uintptr_t)p_stack->current_offset -
                        (uintptr_t)reset_size;
                    /* Address arithmetic must be computed on the absolute
                       address. */
                    /* cppcheck-suppress misra-c2012-11.6 */
                    (void)memset((void*)reset_address, 0, reset_size);
                }

                /* Address arithmetic must be computed on absolute address. */
                /* cppcheck-suppress misra-c2012-11.6 */
                return (void*)p_new_memory;
            }
            else
            {
                return NULL;
            }
        }
    }
    else
    {
        return NULL;
    }
}

void* stack_resize(stack_t* p_stack, void* p_old_memory, size_t old_size,
    size_t new_size)
{
    return stack_resize_align(p_stack, p_old_memory, old_size, new_size,
        DEFAULT_ALIGNMENT);
}