/*******************************************************************************
 * @file
 * @ingroup memory_stack_allocator
 * @brief Stack allocator.
 ******************************************************************************/

#ifndef MEMORY_STACK_ALLOCATOR_H
#define MEMORY_STACK_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief   Stack allocator that uses memory from a buffer provided by the
 *          caller.
 * @defgroup   memory_stack_allocator Stack Allocator
 * @ingroup memory
 * @since   0.1.0
 * @version 0.1.0
 * @details Allocations are provided from the buffer in order and can be freed
 *          individually and all together.
 * @{
 */

/**
 * @brief   State of a stack allocator.
 * @details Initialize using stack_init().
 */
typedef struct stack_t
{
    uint8_t* p_buffer;      /**< Start of the backing buffer. */
    size_t   buffer_length; /**< Size of the backing buffer in bytes. */
    /** Start of the most recent allocation (before its padding and header). */
    size_t   previous_offset;
    size_t   current_offset; /**< Offset of the first unused byte. */
} stack_t;

/**
 * @brief   Header stored directly before each allocation.
 * @details Uses part of the padding generated before the allocation's data.
 */
typedef struct stack_header_t
{
    /** Bytes from the end of the previous allocation's data to this allocation,
     *  header included. */
    size_t padding;
    /** Start of the region of the allocation before this one. */
    size_t previous_offset;
} stack_header_t;

/**
 * @brief   Initialize the stack to allocate from the provided buffer.
 * @param   p_stack A pointer to the stack to initialize.
 * @param   p_backing_buffer A pointer to the buffer the stack allocates from.
 * @param   backing_buffer_length The length of the provided buffer in bytes.
 */
void stack_init(stack_t* p_stack, void* p_backing_buffer,
    size_t backing_buffer_length);

/**
 * @brief   Allocate memory with the given alignment on top of the stack.
 * @details Zeros the allocation before handing it to the caller. The new
 *          allocation becomes the top of the stack.
 * @param   p_stack A pointer to the stack to allocate from.
 * @param   size Number of bytes to allocate.
 * @param   alignment The required alignment (must be power of 2).
 * @return  A pointer to the allocated memory.
 * @retval  NULL    @p p_stack is NULL or the stack doesn't have enough space.
 */
void* stack_alloc_align(stack_t* p_stack, size_t size, size_t alignment);

/**
 * @brief   Allocate memory with #DEFAULT_ALIGNMENT on top of the stack.
 * @details Calls stack_alloc_align() with #DEFAULT_ALIGNMENT.
 * @param   p_stack A pointer to the stack to allocate from.
 * @param   size Number of bytes to allocate.
 * @return  A pointer to the allocated memory.
 * @retval  NULL    @p p_stack is NULL or the stack doesn't have enough space.
 */
void* stack_alloc(stack_t* p_stack, size_t size);

/**
 * @brief   Free the allocation on top of the stack.
 * @details Only the most recent allocation can be freed (LIFO order). The
 *          allocation below it becomes the new top. Does nothing if
 *          @p pointer is NULL, outside the buffer, already freed, or not the
 *          top allocation.
 * @param   p_stack A pointer to the stack the allocation belongs to.
 * @param   pointer A pointer to the allocation to free.
 */
void stack_free(stack_t* p_stack, const void* pointer);

/**
 * @brief   Release all allocations and reset stack to empty state.
 * @details The data isn't zeroed - the caller must be aware that the data is
 *          invalid.
 * @param   p_stack A pointer to the stack to reset.
 */
void stack_free_all(stack_t* p_stack);

/**
 * @brief   Change the size of the allocation on top of the stack.
 * @details Only the top allocation can be resized, to keep the LIFO order.
 *          The allocation is resized in place if it matches the alignment,
 *          else it's moved within its own region. The data is kept up to the
 *          smaller of the two sizes, and added bytes are zeroed. If
 *          @p p_old_memory is NULL or @p old_size is 0, this behaves like
 *          stack_alloc_align(). If @p new_size is 0, the allocation is freed.
 *          On failure, the old allocation is left unchanged.
 * @param   p_stack A pointer to the stack the allocation belongs to.
 * @param   p_old_memory A pointer to the old allocation to resize.
 * @param   old_size Size of the old allocation in bytes.
 * @param   new_size Size of the new allocation in bytes.
 * @param   alignment The required alignment (must be power of 2).
 * @return  A pointer to the resized allocation (may differ from
 *          @p p_old_memory ).
 * @retval  NULL    @p new_size is 0, @p p_stack is NULL, @p p_old_memory is
 *                  not the top allocation, or the stack doesn't have enough
 *                  space.
 */
void* stack_resize_align(stack_t* p_stack, void* p_old_memory, size_t old_size,
    size_t new_size, size_t alignment);

/**
 * @brief   Change the size of the top allocation with #DEFAULT_ALIGNMENT.
 * @details Calls stack_resize_align() with #DEFAULT_ALIGNMENT.
 * @param   p_stack A pointer to the stack the allocation belongs to.
 * @param   p_old_memory A pointer to the old allocation to resize.
 * @param   old_size Size of the old allocation in bytes.
 * @param   new_size Size of the new allocation in bytes.
 * @return  A pointer to the resized allocation (may differ from
 *          @p p_old_memory ).
 * @retval  NULL    @p new_size is 0, @p p_stack is NULL, @p p_old_memory is
 *                  not the top allocation, or the stack doesn't have enough
 *                  space.
 */
void* stack_resize(stack_t* p_stack, void* p_old_memory, size_t old_size,
    size_t new_size);

/** @} */

#endif