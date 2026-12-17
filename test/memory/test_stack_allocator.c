#include "memory/stack_allocator.h"
#include "memory/memory_util.h"

#include "unity.h"

TEST_SOURCE_FILE("src/memory/stack_allocator.c")
TEST_SOURCE_FILE("src/memory/memory_util.c")

#define TESTING_BUFFER_SIZE (128U)

static stack_t g_stack = { 0 };
static uint8_t g_buffer[TESTING_BUFFER_SIZE] = { 0 };

static void check_stack_offsets(size_t expected_previous,
    size_t expected_current)
{
    size_t previous_offset = g_stack.previous_offset;
    size_t current_offset = g_stack.current_offset;
    TEST_ASSERT_EQUAL_size_t(expected_previous, previous_offset);
    TEST_ASSERT_EQUAL_size_t(expected_current, current_offset);
}

void setUp(void)
{
    stack_init(&g_stack, g_buffer, TESTING_BUFFER_SIZE);
}

void tearDown(void)
{
    stack_free_all(&g_stack);
}

void test_stack_init(void)
{
    // Testing that it just returns and doesn't crash the test
    stack_init(NULL, g_buffer, TESTING_BUFFER_SIZE);
    stack_init(&g_stack, NULL, TESTING_BUFFER_SIZE - 1U);

    TEST_ASSERT_EQUAL_PTR(g_buffer, g_stack.p_buffer);
    TEST_ASSERT_EQUAL_size_t(TESTING_BUFFER_SIZE, g_stack.buffer_length);
    TEST_ASSERT_EQUAL_size_t(0U, g_stack.previous_offset);
    TEST_ASSERT_EQUAL_size_t(0U, g_stack.current_offset);

    void* p_address = stack_alloc_align(&g_stack, 1U, 8U);
    TEST_ASSERT_NOT_NULL(p_address);

    TEST_ASSERT_EQUAL_PTR(g_buffer, g_stack.p_buffer);
    TEST_ASSERT_EQUAL_size_t(TESTING_BUFFER_SIZE, g_stack.buffer_length);
    TEST_ASSERT_EQUAL_size_t(0U, g_stack.previous_offset);
    TEST_ASSERT_EQUAL_size_t_MESSAGE(sizeof(stack_header_t) + 1U,
        g_stack.current_offset, "g_stack.current_offset");
}

void test_stack_alloc_align(void)
{
    void* p_address1 = stack_alloc_align(&g_stack, 1U, 8U);
    TEST_ASSERT_NOT_NULL(p_address1);   // current_offset = 17
    void* p_address2 = stack_alloc_align(&g_stack, 1U, 8U);
    TEST_ASSERT_NOT_NULL(p_address2);   // current_offset = 41
    void* p_address3 = stack_alloc_align(&g_stack, 80U, 8U);
    TEST_ASSERT_NULL(p_address3);       // size too big
    void* p_address4 = stack_alloc_align(&g_stack, 1U, 128U);
    TEST_ASSERT_NULL(p_address4);       // alignment too big
}

void test_stack_alloc(void)
{
    void* p_address1 = stack_alloc(&g_stack, 1U);
    TEST_ASSERT_NOT_NULL(p_address1);   // current_offset = 17
    void* p_address2 = stack_alloc(&g_stack, 60U);
    TEST_ASSERT_NOT_NULL(p_address2);   // current_offset = 108
    void* p_address3 = stack_alloc(&g_stack, 1U);
    TEST_ASSERT_NULL(p_address3);       // not enough space with the header
}

void test_stack_free(void)
{
    // Testing that it just returns and doesn't crash the test
    stack_free(NULL, NULL);

    size_t header_size = sizeof(stack_header_t);

    uint8_t* p_address1 = (uint8_t*)stack_alloc_align(&g_stack, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address1);
    uint8_t* p_address2 = (uint8_t*)stack_alloc_align(&g_stack, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address2);
    *p_address1 = 25U;
    *p_address2 = 42U;

    size_t previous_offset = g_stack.previous_offset;
    size_t current_offset = g_stack.current_offset;
    TEST_ASSERT_EQUAL_size_t(header_size + 1U, previous_offset);
    TEST_ASSERT_EQUAL_size_t((2U * header_size) + 2U, current_offset);

    stack_free(&g_stack, p_address1);
    check_stack_offsets(header_size + 1U, (2U * header_size) + 2U);

    stack_free(&g_stack, p_address2);
    check_stack_offsets(0U, header_size + 1U);
    TEST_ASSERT_EQUAL_UINT8(42U, *p_address2);

    stack_free(&g_stack, p_address2);
    check_stack_offsets(0U, header_size + 1U);

    void* p_out_of_bounds =
        (void*)((uintptr_t)p_address1 - (uintptr_t)header_size - 2U);
    stack_free(&g_stack, p_out_of_bounds);
    check_stack_offsets(0U, header_size + 1U);

    uint8_t* p_address3 = (uint8_t*)stack_alloc_align(&g_stack, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address3);
    TEST_ASSERT_EQUAL_PTR(p_address2, p_address3);
    TEST_ASSERT_NOT_EQUAL_UINT8(42U, *p_address3);
    *p_address3 = 79U;
    TEST_ASSERT_NOT_EQUAL_UINT8(0U, *p_address3);
}

void test_stack_free_all(void)
{
    void* p_address = stack_alloc_align(&g_stack, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address);
    check_stack_offsets(0U, sizeof(stack_header_t) + 1U);

    stack_free_all(&g_stack);
    check_stack_offsets(0U, 0U);
}

void test_stack_resize_align(void)
{
    size_t header_size = sizeof(stack_header_t);
    uintptr_t stack_start = (uintptr_t)g_stack.p_buffer;

    // NULL as old address behaves like allocation
    uint8_t* p_address1 = 
        (uint8_t*)stack_resize_align(&g_stack, NULL, 0U, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address1);
    check_stack_offsets(0U, header_size + 1U);

    // Zero as old size behaves like allocation
    uint8_t* p_address2 =
        (uint8_t*)stack_resize_align(&g_stack, p_address1, 0U, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address2);
    check_stack_offsets(header_size + 1U, (2 * header_size) + 2U);

    // Only the top allocation can be resized
    void* p_address1_resized = 
        stack_resize_align(&g_stack, p_address1, 1U, 2U, 1U);
    TEST_ASSERT_NULL(p_address1_resized);
    check_stack_offsets(header_size + 1U, (2 * header_size) + 2U);

    // Growing keeps the data and zeros the added space
    *p_address2 = 42U;
    p_address2[1] = 0xFFU;
    uint8_t* p_address2_resized =
        (uint8_t*)stack_resize_align(&g_stack, p_address2, 1U, 4U, 1U);
    TEST_ASSERT_EQUAL_PTR(p_address2, p_address2_resized);
    check_stack_offsets(header_size + 1U, (2U * header_size) + 5U);
    TEST_ASSERT_EQUAL_UINT8(42U, p_address2_resized[0]);
    TEST_ASSERT_EQUAL_UINT8(0U, p_address2_resized[1]);

    // Shrinking keeps the data
    p_address2[1] = 25U;
    p_address2_resized = 
        (uint8_t*)stack_resize_align(&g_stack, p_address2_resized, 4U, 2U, 1U);
    TEST_ASSERT_EQUAL_PTR(p_address2, p_address2_resized);
    check_stack_offsets(header_size + 1U, (2U * header_size) + 3U);
    TEST_ASSERT_EQUAL_UINT8(42U, p_address2_resized[0]);
    TEST_ASSERT_EQUAL_UINT8(25U, p_address2_resized[1]);

    // Requsting too much space for resize fails
    void* p_address3 = stack_resize_align(&g_stack, p_address2_resized, 2U, 
        TESTING_BUFFER_SIZE, 1U);
    TEST_ASSERT_NULL(p_address3);
    check_stack_offsets(header_size + 1U, (2U * header_size) + 3U);

    // Resizing with new alignment can move the data
    uint8_t* p_expected_address = (uint8_t*)(((uintptr_t)p_address1 + 1U + 
        header_size + 7U) & ~(uintptr_t)7U);
    uint8_t* p_address2_moved =
        (uint8_t*)stack_resize_align(&g_stack, p_address2_resized, 2U, 4U, 8U);
    TEST_ASSERT_EQUAL_PTR(p_expected_address, p_address2_moved);
    size_t moved_offset = (size_t)((uintptr_t)p_address2_moved - stack_start);
    check_stack_offsets(header_size + 1U, moved_offset + 4U);
    TEST_ASSERT_EQUAL_UINT8(42U, p_address2_moved[0]);
    TEST_ASSERT_EQUAL_UINT8(25U, p_address2_moved[1]);
    TEST_ASSERT_EQUAL_UINT8(0U, p_address2_moved[2]);
    TEST_ASSERT_EQUAL_UINT8(0U, p_address2_moved[3]);

    // Zero as new size frees allocation
    p_address3 = stack_resize_align(&g_stack, p_address2_moved, 4U, 0U, 8U);
    TEST_ASSERT_NULL(p_address3);
    check_stack_offsets(0U, header_size + 1U);

    // The allocation before is now the top
    p_address1_resized = stack_resize_align(&g_stack, p_address1, 1U, 2U, 1U);
    TEST_ASSERT_EQUAL_PTR(p_address1, p_address1_resized);
    check_stack_offsets(0U, header_size + 2U);
}

void test_stack_resize(void)
{
    size_t header_size = sizeof(stack_header_t);
    uintptr_t stack_start = (uintptr_t)g_stack.p_buffer;
    uintptr_t align_mask = (uintptr_t)DEFAULT_ALIGNMENT - 1U;

    void* p_expected1 =
        (void*)((stack_start + header_size + align_mask) & ~align_mask);
    uint8_t* p_address1 = (uint8_t*)stack_resize(&g_stack, NULL, 0U, 1U);
    TEST_ASSERT_EQUAL_PTR(p_expected1, p_address1);
    size_t region1_end = (size_t)((uintptr_t)p_address1 + 1U - stack_start);
    check_stack_offsets(0U, region1_end);

    uintptr_t region2_start = (uintptr_t)p_address1 + 1U;
    void* p_address2 = stack_alloc_align(&g_stack, 1U, 1U);
    TEST_ASSERT_NOT_NULL(p_address2);
    void* p_expected2_moved = 
        (void*)((region2_start + header_size + align_mask) & ~align_mask);
    void* p_address2_moved = stack_resize(&g_stack, p_address2, 1U, 2U);
    TEST_ASSERT_EQUAL_PTR(p_expected2_moved, p_address2_moved);
    size_t moved_offset = (size_t)((uintptr_t)p_address2_moved - stack_start);
    check_stack_offsets(region1_end, moved_offset + 2U);

    void* p_address2_resized = stack_resize(&g_stack, p_address2_moved, 2U, 4U);
    TEST_ASSERT_EQUAL_PTR(p_address2_moved, p_address2_resized);
    check_stack_offsets(region1_end, moved_offset + 4U);
}

void test_passing_null_parameters(void)
{
    void* pointer = NULL;

    pointer = stack_alloc_align(NULL, 1U, 1U);
    TEST_ASSERT_NULL(pointer);
    pointer = stack_alloc(NULL, 1U);
    TEST_ASSERT_NULL(pointer);
    pointer = stack_resize_align(NULL, NULL, 1U, 2U, 8U);
    TEST_ASSERT_NULL(pointer);
    pointer = stack_resize(NULL, NULL, 1U, 2U);
    TEST_ASSERT_NULL(pointer);
}