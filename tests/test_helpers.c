/**
 * @file test_helpers.c
 * @brief Unit tests for ZUC-256 helper functions
 *
 * This file contains unit tests for the helper functions, including:
 * - L1/L2 linear transformation tests
 * - state_clear function tests
 * - GET_U16_BE macro tests
 */

#include "../src/zuc256_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test result tracking */
static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

/* Test macros */
#define TEST_START(name) \
    do { \
        printf("Testing: %s...", name); \
        tests_run++; \
    } while(0)

#define TEST_PASS() \
    do { \
        printf(" PASSED\n"); \
        tests_passed++; \
    } while(0)

#define TEST_FAIL(msg) \
    do { \
        printf(" FAILED: %s\n", msg); \
        tests_failed++; \
    } while(0)

#define ASSERT_EQ(a, b, msg) \
    do { \
        if ((a) != (b)) { \
            TEST_FAIL(msg); \
            return; \
        } \
    } while(0)

#define ASSERT_NEQ(a, b, msg) \
    do { \
        if ((a) == (b)) { \
            TEST_FAIL(msg); \
            return; \
        } \
    } while(0)

#define ASSERT_PTR_NULL(ptr, msg) \
    do { \
        if ((ptr) != NULL) { \
            TEST_FAIL(msg); \
            return; \
        } \
    } while(0)

#define ASSERT_PTR_NOT_NULL(ptr, msg) \
    do { \
        if ((ptr) == NULL) { \
            TEST_FAIL(msg); \
            return; \
        } \
    } while(0)

/* ============================================================================
 * GET_U16_BE Macro Tests
 * ============================================================================ */

/**
 * @brief Test GET_U16_BE macro with big-endian byte array
 */
void test_get_u16_be_basic(void) {
    TEST_START("GET_U16_BE basic functionality");

    uint8_t bytes[2] = {0x12, 0x34};
    uint16_t result = GET_U16_BE(bytes);

    ASSERT_EQ(result, 0x1234, "GET_U16_BE returned incorrect value");
    TEST_PASS();
}

/**
 * @brief Test GET_U16_BE with minimum value
 */
void test_get_u16_be_min(void) {
    TEST_START("GET_U16_BE minimum value (0x0000)");

    uint8_t bytes[2] = {0x00, 0x00};
    uint16_t result = GET_U16_BE(bytes);

    ASSERT_EQ(result, 0x0000, "GET_U16_BE min value incorrect");
    TEST_PASS();
}

/**
 * @brief Test GET_U16_BE with maximum value
 */
void test_get_u16_be_max(void) {
    TEST_START("GET_U16_BE maximum value (0xFFFF)");

    uint8_t bytes[2] = {0xFF, 0xFF};
    uint16_t result = GET_U16_BE(bytes);

    ASSERT_EQ(result, 0xFFFF, "GET_U16_BE max value incorrect");
    TEST_PASS();
}

/**
 * @brief Test GET_U16_BE with alternating bits
 */
void test_get_u16_be_alternating(void) {
    TEST_START("GET_U16_BE alternating bits (0xAA55)");

    uint8_t bytes[2] = {0xAA, 0x55};
    uint16_t result = GET_U16_BE(bytes);

    ASSERT_EQ(result, 0xAA55, "GET_U16_BE alternating bits incorrect");
    TEST_PASS();
}

/**
 * @brief Test GET_U16_BE with swapped bytes
 */
void test_get_u16_be_byte_swap(void) {
    TEST_START("GET_U16_BE byte swap detection");

    uint8_t bytes[2] = {0x34, 0x12};
    uint16_t result = GET_U16_BE(bytes);

    ASSERT_EQ(result, 0x3412, "GET_U16_BE byte order incorrect");
    TEST_PASS();
}

/* ============================================================================
 * L1/L2 Transform Tests
 * ============================================================================ */

/**
 * @brief Test L1 transform with zero input
 */
void test_l1_zero(void) {
    TEST_START("L1 transform with zero input");

    zuc256_word_t input = 0x00000000;
    zuc256_word_t result = zuc256_test_l1(input);

    /* L(0) should be 0 */
    ASSERT_EQ(result, 0x00000000, "L1(0) should be 0");
    TEST_PASS();
}

/**
 * @brief Test L1 transform with maximum value
 */
void test_l1_max(void) {
    TEST_START("L1 transform with 0xFFFFFFFF");

    zuc256_word_t input = 0xFFFFFFFF;
    zuc256_word_t result = zuc256_test_l1(input);

    /* Known test vector: L(0xFFFFFFFF) */
    /* This is a deterministic calculation we can verify */
    ASSERT_NEQ(result, 0x00000000, "L1(0xFFFFFFFF) should not be 0");
    ASSERT_NEQ(result, 0xFFFFFFFF, "L1(0xFFFFFFFF) should not be unchanged");
    TEST_PASS();
}

/**
 * @brief Test L1 transform with single bit set
 */
void test_l1_single_bit(void) {
    TEST_START("L1 transform with single bit");

    zuc256_word_t input = 0x00000001;  /* Only LSB set */
    zuc256_word_t result = zuc256_test_l1(input);

    /* L(X) = X ^ (X << 2) ^ (X << 10) ^ (X << 18) ^ (X << 24) */
    /* L(0x00000001) = 0x00000001 ^ 0x00000004 ^ 0x00000400 ^ 0x00040000 ^ 0x01000000 */
    /*              = 0x01040405 */
    ASSERT_EQ(result, 0x01040405, "L1 single bit calculation incorrect");
    TEST_PASS();
}

/**
 * @brief Test L1 and L2 produce same result
 */
void test_l1_l2_equivalence(void) {
    TEST_START("L1 and L2 equivalence");

    /* Test multiple random values */
    zuc256_word_t test_values[] = {
        0x12345678,
        0x9ABCDEF0,
        0x00000001,
        0xFFFFFFFF,
        0x55555555,
        0xAAAAAAAA
    };

    for (size_t i = 0; i < sizeof(test_values) / sizeof(test_values[0]); i++) {
        zuc256_word_t input = test_values[i];
        zuc256_word_t l1_result = zuc256_test_l1(input);
        zuc256_word_t l2_result = zuc256_test_l2(input);

        ASSERT_EQ(l1_result, l2_result, "L1 and L2 should produce identical results");
    }

    TEST_PASS();
}

/**
 * @brief Test L1 transform is deterministic
 */
void test_l1_deterministic(void) {
    TEST_START("L1 transform determinism");

    zuc256_word_t input = 0xDEADBEEF;
    zuc256_word_t result1 = zuc256_test_l1(input);
    zuc256_word_t result2 = zuc256_test_l1(input);

    ASSERT_EQ(result1, result2, "L1 should be deterministic");
    TEST_PASS();
}

/* ============================================================================
 * state_clear Function Tests
 * ============================================================================ */

/**
 * @brief Test state_clear with NULL pointer
 */
void test_state_clear_null(void) {
    TEST_START("state_clear with NULL pointer");

    /* Should not crash */
    zuc256_state_clear(NULL);

    TEST_PASS();
}

/**
 * @brief Test state_clear zeroes all fields
 */
void test_state_clear_zeroes(void) {
    TEST_START("state_clear zeroes all fields");

    zuc256_state_t state;

    /* Initialize with non-zero values */
    memset(state.s, 0xFF, sizeof(state.s));
    state.R1 = 0x7FFFFFFF;
    state.R2 = 0x7FFFFFFF;
    state.bitcount = 999;
    state.initialized = 1;

    /* Clear the state */
    zuc256_state_clear(&state);

    /* Verify all fields are zero */
    for (int i = 0; i < ZUC256_LFSR_SIZE; i++) {
        ASSERT_EQ(state.s[i], 0, "LFSR register should be zero");
    }

    ASSERT_EQ(state.R1, 0, "R1 should be zero");
    ASSERT_EQ(state.R2, 0, "R2 should be zero");
    ASSERT_EQ(state.bitcount, 0, "bitcount should be zero");
    ASSERT_EQ(state.initialized, 0, "initialized flag should be zero");

    TEST_PASS();
}

/**
 * @brief Test state_clear handles partial initialization
 */
void test_state_clear_partial(void) {
    TEST_START("state_clear with partial state");

    zuc256_state_t state;

    /* Set only some fields */
    state.s[0] = 0x12345678 & ZUC256_WORD_MASK;
    state.s[15] = 0x9ABCDEF0 & ZUC256_WORD_MASK;
    state.R1 = 0x11111111;
    state.bitcount = 31;

    /* Clear */
    zuc256_state_clear(&state);

    /* Verify cleared */
    ASSERT_EQ(state.s[0], 0, "s[0] should be zero");
    ASSERT_EQ(state.s[15], 0, "s[15] should be zero");
    ASSERT_EQ(state.R1, 0, "R1 should be zero");
    ASSERT_EQ(state.bitcount, 0, "bitcount should be zero");

    TEST_PASS();
}

/* ============================================================================
 * Test Runner
 * ============================================================================ */

int main(void) {
    printf("=================================================\n");
    printf("ZUC-256 Helper Functions Unit Tests\n");
    printf("=================================================\n\n");

    /* GET_U16_BE tests */
    printf("GET_U16_BE Macro Tests:\n");
    printf("------------------------\n");
    test_get_u16_be_basic();
    test_get_u16_be_min();
    test_get_u16_be_max();
    test_get_u16_be_alternating();
    test_get_u16_be_byte_swap();
    printf("\n");

    /* L1/L2 transform tests */
    printf("L1/L2 Transform Tests:\n");
    printf("----------------------\n");
    test_l1_zero();
    test_l1_max();
    test_l1_single_bit();
    test_l1_l2_equivalence();
    test_l1_deterministic();
    printf("\n");

    /* state_clear tests */
    printf("state_clear Function Tests:\n");
    printf("---------------------------\n");
    test_state_clear_null();
    test_state_clear_zeroes();
    test_state_clear_partial();
    printf("\n");

    /* Print summary */
    printf("=================================================\n");
    printf("Test Summary:\n");
    printf("=================================================\n");
    printf("Total tests:  %d\n", tests_run);
    printf("Passed:       %d\n", tests_passed);
    printf("Failed:       %d\n", tests_failed);
    printf("=================================================\n");

    if (tests_failed > 0) {
        printf("RESULT: FAILED\n");
        return 1;
    } else {
        printf("RESULT: ALL TESTS PASSED\n");
        return 0;
    }
}
