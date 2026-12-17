#include "memory/arena_allocator.h"
#include "memory/memory_util.h"

#include "unity.h"

TEST_SOURCE_FILE("src/memory/arena_allocator.c")
TEST_SOURCE_FILE("src/memory/memory_util.c")

#define TESTING_BUFFER_SIZE (8U)

static arena_t g_arena = { 0 };
static uint8_t g_buffer[TESTING_BUFFER_SIZE] = { 0 };

void setUp(void)
{
    arena_init(&g_arena, g_buffer, TESTING_BUFFER_SIZE);
}

void tearDown(void)
{
    arena_free_all(&g_arena);
}

void test_arena_init(void)
{
    // Testing that it just returns and doesn't crash the test
    arena_init(NULL, g_buffer, TESTING_BUFFER_SIZE);
    arena_init(&g_arena, NULL, TESTING_BUFFER_SIZE - 1U);

    TEST_ASSERT_EQUAL_PTR(g_buffer, g_arena.p_buffer);
    TEST_ASSERT_EQUAL_size_t(TESTING_BUFFER_SIZE, g_arena.buffer_length);
    TEST_ASSERT_EQUAL_size_t(0U, g_arena.previous_offset);
    TEST_ASSERT_EQUAL_size_t(0U, g_arena.current_offset);

    void* p_address = arena_alloc_align(&g_arena, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address);

    TEST_ASSERT_EQUAL_PTR(g_buffer, g_arena.p_buffer);
    TEST_ASSERT_EQUAL_size_t(TESTING_BUFFER_SIZE, g_arena.buffer_length);
    TEST_ASSERT_EQUAL_size_t(1U, g_arena.current_offset);
}

void test_arena_alloc_align(void)
{
    void* p_address1 = arena_alloc_align(&g_arena, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address1);
    void* p_address2 = arena_alloc_align(&g_arena, 2U, 1U);
    TEST_ASSERT_NOT_NULL(p_address2);
    void* p_address3 = arena_alloc_align(&g_arena, 4U, 1U);
    TEST_ASSERT_NOT_NULL(p_address3);
    void* p_address4 = arena_alloc_align(&g_arena, 2U, 1U);
    TEST_ASSERT_NULL(p_address4);
    arena_free_all(&g_arena);

    p_address1 = arena_alloc_align(&g_arena, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address1);
    p_address2 = arena_alloc_align(&g_arena, 1U, 8U);
    TEST_ASSERT_NULL(p_address2);
}

void test_arena_alloc(void)
{
    arena_t arena = { 0 };
    uint8_t buffer[DEFAULT_ALIGNMENT * 2] = { 0 };
    arena_init(&arena, buffer, DEFAULT_ALIGNMENT * 2);

    void* p_address1 = arena_alloc(&arena, 1U);
    TEST_ASSERT_NOT_NULL(p_address1);
    void* p_address2 = arena_alloc(&arena, 1U);
    TEST_ASSERT_NOT_NULL(p_address2);
    void* p_address3 = arena_alloc(&arena, 1U);
    TEST_ASSERT_NULL(p_address3);
}

void test_arena_resize_align(void)
{
    void* p_address1 = arena_alloc_align(&g_arena, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address1);

    void* p_address2 = arena_resize_align(&g_arena, NULL, 1U, 2U, 1U);
    TEST_ASSERT_NOT_NULL(p_address2);
    TEST_ASSERT_EQUAL_size_t((uintptr_t)p_address1 + 1U, (uintptr_t)p_address2);

    void* p_address3 = arena_resize_align(&g_arena, p_address2, 0U, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address3);
    TEST_ASSERT_EQUAL_size_t((uintptr_t)p_address2 + 2U, (uintptr_t)p_address3);

    void* p_address4 = (void*)((uintptr_t)g_arena.p_buffer + 4U);
    void* p_address4_resized = 
        arena_resize_align(&g_arena, p_address4, 1U, 1U, 1U);
    TEST_ASSERT_NULL(p_address4_resized);
    p_address4 = (void*)((uintptr_t)g_arena.p_buffer - 1U);
    p_address4_resized = arena_resize_align(&g_arena, p_address4, 1U, 1U, 1U);
    TEST_ASSERT_NULL(p_address4_resized);

    void* p_address3_resized = 
        arena_resize_align(&g_arena, p_address3, 1U, 2U, 1U);
    TEST_ASSERT_EQUAL_PTR(p_address3, p_address3_resized);

    p_address3_resized = arena_resize_align(&g_arena, p_address3, 2U, 7U, 1U);
    TEST_ASSERT_NULL(p_address3_resized);

    void* p_address2_resized =
        arena_resize_align(&g_arena, p_address2, 2U, 1U, 1U);
    TEST_ASSERT_EQUAL_PTR(p_address2, p_address2_resized);

    void* p_address1_resized =
        arena_resize_align(&g_arena, p_address1, 1U, 2U, 1U);
    TEST_ASSERT_NOT_NULL(p_address1_resized);
}

void test_arena_resize(void)
{
    arena_t arena = { 0 };
    uint8_t buffer[DEFAULT_ALIGNMENT * 3U] = { 0 };
    arena_init(&arena, buffer, sizeof(buffer));

    void* p_address1 = arena_resize(&arena, NULL, 0U, 3U);
    TEST_ASSERT_NOT_NULL(p_address1);
    void* p_address2 = arena_resize(&arena, NULL, 0U, 5U);
    TEST_ASSERT_NOT_NULL(p_address2);

    void* p_address2_resized = arena_resize(&arena, p_address2, 5U, 7U);
    TEST_ASSERT_EQUAL_PTR(p_address2, p_address2_resized);

    void* p_address1_resized = arena_resize(&arena, p_address1, 3U, 6U);
    TEST_ASSERT_NOT_NULL(p_address1_resized);
}

void test_arena_free_all(void)
{
    void* p_address = arena_alloc_align(&g_arena, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address);
    TEST_ASSERT_EQUAL_size_t(0U, g_arena.previous_offset);
    TEST_ASSERT_EQUAL_size_t(1U, g_arena.current_offset);

    arena_free_all(&g_arena);
    TEST_ASSERT_EQUAL_size_t(0U, g_arena.previous_offset);
    TEST_ASSERT_EQUAL_size_t(0U, g_arena.current_offset);
}

void test_passing_null_arguments(void)
{
    void* pointer = NULL;

    pointer = arena_alloc_align(NULL, 0U, 0U);
    TEST_ASSERT_NULL(pointer);
    pointer = arena_alloc(NULL, 0U);
    TEST_ASSERT_NULL(pointer);
    pointer = arena_resize_align(NULL, NULL, 0U, 0U, 0U);
    TEST_ASSERT_NULL(pointer);
    pointer = arena_resize(NULL, NULL, 0U, 0U);
    TEST_ASSERT_NULL(pointer);
}