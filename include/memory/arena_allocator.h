/*******************************************************************************
 * @file
 * @ingroup memory_arena_allocator
 * @brief Linear (arena) allocator.
 ******************************************************************************/

#ifndef MEMORY_ARENA_ALLOCATOR_H
#define MEMORY_ARENA_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief   Linear/Arena allocator that uses memory from a buffer provided by
 *          the caller.
 * @defgroup   memory_arena_allocator Arena Allocator
 * @ingroup memory 
 * @since   0.1.0
 * @version 0.1.0
 * @details Allocations are provided from the buffer in order and cannot be 
 *          freed individually. All allocations are released together when
 *          calling for arena_free_all().
 * @{
 */

/**
 * @brief   Alignment used by arena_alloc() and arena_resize().
 */
#define DEFAULT_ALIGNMENT (2U * sizeof(void*))

/**
 * @brief   State of an arena allocator.
 * @details Initialize using arena_init().
 */
typedef struct arena_t
{
    uint8_t*    p_buffer;           /**< Start of the backing buffer. */
    size_t      buffer_length;      /**< Size of the backing buffer in bytes. */
    size_t      previous_offset;    /**< Offset of the most recent allocation */
    size_t      current_offset;     /**< Offset of the first unused byte. */
} arena_t;

/**
 * @brief   Initialize the arena to allocate from the provided buffer.
 * @param   p_arena A pointer to the arena to initialize.
 * @param   p_backing_buffer A pointer to the buffer the arena allocates from.
 * @param   backing_buffer_length The length of the provided buffer in bytes.
 */
void arena_init(arena_t* p_arena, void* p_backing_buffer,
    size_t backing_buffer_length);

/**
 * @brief   Allocate memory with the given alignment.
 * @details Zeros the allocation before handing it to the caller.
 * @param   p_arena A pointer to the arena to allocate from.
 * @param   size Number of bytes to allocate.
 * @param   alignment The required alignment (must be power of 2).
 * @return  A pointer to the allocated memory.
 * @retval  NULL    @p p_arena is NULL or the arena doesn't have enough space.
 */
void* arena_alloc_align(arena_t* p_arena, size_t size, size_t alignment);

/**
 * @brief   Allocate memory aligned to #DEFAULT_ALIGNMENT.
 * @details calls arena_alloc_align() with #DEFAULT_ALIGNMENT.
 * @param   p_arena A pointer to the arena to allocate from.
 * @param   size Number of bytes to allocate.
 * @return  A pointer to the allocated memory.
 * @retval  NULL    @p p_arena is NULL or the arena doesn't have enough space.
 */
void* arena_alloc(arena_t* p_arena, size_t size);

/**
 * @brief   Change the size of an allocation made from the arena.
 * @details Does not implement defragmentation of any sort. Expanding an
 *          allocation creates a new allocation and copies the data from the
 *          old space. Shrinking an allocation, while the matches the new
 *          alignment keeps the allocation in place, else creates new allocation
 *          and copies data. If @p p_old_memory is NULL or @p old_size is 0, 
 *          this behaves like arena_alloc_align().
 * @param   p_arena A pointer to the arena the allocation belongs to.
 * @param   p_old_memory A pointer to the old allocation to resize.
 * @param   old_size Size of the old allocation in bytes.
 * @param   new_size Size of the new allocation in bytes.
 * @param   alignment The required alignment (must be power of 2).
 * @return  A pointer to the newly allocated memory (may differ from
 *          @p p_old_memory ).
 * @retval  NULL    @p p_arena is NULL, @p p_old_memory does not belong to the
 *                  arena, or the arena doesn't have enough space.
 */
void* arena_resize_align(arena_t* p_arena, void* p_old_memory, size_t old_size,
    size_t new_size, size_t alignment);

/**
 * @brief   Change the size of an allocation, aligned to #DEFAULT_ALIGNMENT.
 * @details Calls arena_resize_align() with #DEFAULT_ALIGNMENT.
 * @param   p_arena A pointer to the arena the allocation belongs to.
 * @param   p_old_memory A pointer to the old allocation to resize.
 * @param   old_size Size of the old allocation in bytes.
 * @param   new_size Size of the new allocation in bytes.
 * @return  A pointer to the newly allocated memory (may differ from
 *          @p p_old_memory ).
 * @retval  NULL    @p p_arena is NULL, @p p_old_memory does not belong to the
 *                  arena, or the arena doesn't have enough space.
 */
void* arena_resize(arena_t* p_arena, void* p_old_memory, size_t old_size,
    size_t new_size);

/**
 * @brief   Do nothing.
 * @details Provided solely for API completeness.
 * @param   p_arena A pointer to the arena the allocation belongs to.
 * @param   pointer A pointer to the allocation to free.
 */
void arena_free(arena_t* p_arena, void* pointer);

/**
 * @brief   Release all allocations and reset arena to empty state.
 * @details The data isn't zeroed - the caller must be aware that the data is
 *          invalid.
 * @param   p_arena A pointer to the arena to reset.
 */
void arena_free_all(arena_t* p_arena);

/** @} */
#endif