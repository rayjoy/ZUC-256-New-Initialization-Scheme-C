/**
 * @file test_bru.c
 * @brief Unit tests for ZUC-256 Bit Reorganization (BRU) function
 *
 * This file contains unit tests for the bit reorganization function,
 * testing the extraction and combination of bits from LFSR registers
 * to form X0, X1, X2, X3 values.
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
 * Basic Functionality Tests
 * ============================================================================ */

/**
 * @brief Test bit reorganization with simple known values
 */
void test_bru_simple_values(void) {
    TEST_START("Bit reorganization with simple values");

    /* Create a test state with known values */
    zuc256_state_t state;

    /* Initialize all LFSR registers to simple test values */
    for (int i = 0; i < 16; i++) {
        /* Create simple 31-bit values where:
         * - bits [30:23] = i (high byte)
         * - bits [7:0] = 0xAA (low byte)
         */
        /* Use i directly as it's already <= 15 (4-bit), so shifting by 23 puts it in the right place */
        state.s[i] = ((uint32_t)(i) << 23) | 0x000000AA;
        state.s[i] &= ZUC256_WORD_MASK; /* Ensure 31 bits */
    }

    uint32_t X0, X1, X2, X3;
    int result = zuc256_bit_reorganization(&state, &X0, &X1, &X2, &X3);

    ASSERT_EQ(result, ZUC256_SUCCESS, "Function should succeed");

    /* Expected X0: s[15] high || s[14] low || s[13] low || s[12] low */
    /* X0 = s[15] high || s[14] low || s[13] low || s[12] low */
    /* s[15]: high=15 (extracted with >> 23 & 0xFF) -> bits [31:24] */
    /* s[14]: low=0xAA (extracted with & 0xFF) -> bits [23:16] */
    /* s[13]: low=0xAA (extracted with & 0xFF) -> bits [15:8] */
    /* s[12]: low=0xAA (extracted with & 0xFF) -> bits [7:0] */
    uint32_t expected_X0 = (15 << 24) | (0xAA << 16) | (0xAA << 8) | 0xAA;

    
    ASSERT_EQ(X0, expected_X0, "X0 calculation incorrect");

    /* X1 = s[11] high || s[10] low || s[9] low || s[8] low */
    uint32_t expected_X1 = (11 << 24) | (0xAA << 16) | (0xAA << 8) | 0xAA;
    ASSERT_EQ(X1, expected_X1, "X1 calculation incorrect");

    /* X2 = s[7] high || s[6] low || s[5] low || s[4] low */
    uint32_t expected_X2 = (7 << 24) | (0xAA << 16) | (0xAA << 8) | 0xAA;
    ASSERT_EQ(X2, expected_X2, "X2 calculation incorrect");

    /* X3 = s[3] high || s[2] low || s[1] low || s[0] low */
    uint32_t expected_X3 = (3 << 24) | (0xAA << 16) | (0xAA << 8) | 0xAA;
    ASSERT_EQ(X3, expected_X3, "X3 calculation incorrect");

    TEST_PASS();
}

/**
 * @brief Test bit reorganization with zero values
 */
void test_bru_zero_values(void) {
    TEST_START("Bit reorganization with all zeros");

    zuc256_state_t state;
    memset(state.s, 0, sizeof(state.s));

    uint32_t X0, X1, X2, X3;
    int result = zuc256_bit_reorganization(&state, &X0, &X1, &X2, &X3);

    ASSERT_EQ(result, ZUC256_SUCCESS, "Function should succeed");
    ASSERT_EQ(X0, 0x00000000, "X0 should be all zeros");
    ASSERT_EQ(X1, 0x00000000, "X1 should be all zeros");
    ASSERT_EQ(X2, 0x00000000, "X2 should be all zeros");
    ASSERT_EQ(X3, 0x00000000, "X3 should be all zeros");

    TEST_PASS();
}

/**
 * @brief Test bit reorganization with maximum values
 */
void test_bru_max_values(void) {
    TEST_START("Bit reorganization with maximum values");

    zuc256_state_t state;

    /* Initialize all LFSR registers to maximum 31-bit value */
    for (int i = 0; i < 16; i++) {
        state.s[i] = ZUC256_WORD_MASK; /* 0x7FFFFFFF */
    }

    uint32_t X0, X1, X2, X3;
    int result = zuc256_bit_reorganization(&state, &X0, &X1, &X2, &X3);

    ASSERT_EQ(result, ZUC256_SUCCESS, "Function should succeed");

    /* For each X value:
     * high byte = (0x7FFFFFFF >> 23) & 0xFF = 0xFF
     * low bytes = 0x7FFFFFFF & 0xFF = 0xFF
     * So X = 0xFF << 24 | 0xFF << 16 | 0xFF << 8 | 0xFF = 0xFFFFFFFF
     */
    uint32_t expected_value = 0xFFFFFFFF;

    
    ASSERT_EQ(X0, expected_value, "X0 with max values incorrect");
    ASSERT_EQ(X1, expected_value, "X1 with max values incorrect");
    ASSERT_EQ(X2, expected_value, "X2 with max values incorrect");
    ASSERT_EQ(X3, expected_value, "X3 with max values incorrect");

    TEST_PASS();
}

/* ============================================================================
 * Edge Case Tests
 * ============================================================================ */

/**
 * @brief Test bit reorganization with NULL state pointer
 */
void test_bru_null_state(void) {
    TEST_START("Bit reorganization with NULL state pointer");

    uint32_t X0, X1, X2, X3;
    int result = zuc256_bit_reorganization(NULL, &X0, &X1, &X2, &X3);

    ASSERT_EQ(result, ZUC256_ERROR_NULL_PTR, "Should return NULL pointer error");

    TEST_PASS();
}

/**
 * @brief Test bit reorganization with NULL output pointers
 */
void test_bru_null_outputs(void) {
    TEST_START("Bit reorganization with NULL output pointers");

    zuc256_state_t state;
    memset(state.s, 0, sizeof(state.s));
    uint32_t X0, X1, X2, X3;

    int result = zuc256_bit_reorganization(&state, NULL, &X1, &X2, &X3);
    ASSERT_EQ(result, ZUC256_ERROR_NULL_PTR, "Should return NULL pointer error for X0");

    result = zuc256_bit_reorganization(&state, &X0, NULL, &X2, &X3);
    ASSERT_EQ(result, ZUC256_ERROR_NULL_PTR, "Should return NULL pointer error for X1");

    result = zuc256_bit_reorganization(&state, &X0, &X1, NULL, &X3);
    ASSERT_EQ(result, ZUC256_ERROR_NULL_PTR, "Should return NULL pointer error for X2");

    result = zuc256_bit_reorganization(&state, &X0, &X1, &X2, NULL);
    ASSERT_EQ(result, ZUC256_ERROR_NULL_PTR, "Should return NULL pointer error for X3");

    TEST_PASS();
}

/* ============================================================================
 * Byte Extraction Tests
 * ============================================================================ */

/**
 * @brief Test extraction of high and low bytes
 */
void test_bru_byte_extraction(void) {
    TEST_START("Bit reorganization byte extraction");

    zuc256_state_t state;

    /* Test specific byte patterns */
    state.s[15] = (0x12 << 23) | 0x34;  /* High=0x12, Low=0x34 */
    state.s[14] = (0x56 << 23) | 0x78;  /* High=0x56, Low=0x78 */
    state.s[13] = (0x9A << 23) | 0xBC;  /* High=0x9A, Low=0xBC */
    state.s[12] = (0xDE << 23) | 0xF0;  /* High=0xDE, Low=0xF0 */

    /* Set remaining registers to test X1, X2, X3 */
    state.s[11] = (0x11 << 23) | 0x22;
    state.s[10] = (0x33 << 23) | 0x44;
    state.s[9]  = (0x55 << 23) | 0x66;
    state.s[8]  = (0x77 << 23) | 0x88;

    state.s[7]  = (0x99 << 23) | 0xAA;
    state.s[6]  = (0xBB << 23) | 0xCC;
    state.s[5]  = (0xDD << 23) | 0xEE;
    state.s[4]  = (0xFF << 23) | 0x00;

    state.s[3]  = (0x01 << 23) | 0x02;
    state.s[2]  = (0x03 << 23) | 0x04;
    state.s[1]  = (0x05 << 23) | 0x06;
    state.s[0]  = (0x07 << 23) | 0x08;

    uint32_t X0, X1, X2, X3;
    int result = zuc256_bit_reorganization(&state, &X0, &X1, &X2, &X3);

    ASSERT_EQ(result, ZUC256_SUCCESS, "Function should succeed");

    /* X0 = 0x12 << 24 | 0x78 << 16 | 0xBC << 8 | 0xF0 */
    uint32_t expected_X0 = (0x12 << 24) | (0x78 << 16) | (0xBC << 8) | 0xF0;
    ASSERT_EQ(X0, expected_X0, "X0 byte extraction incorrect");

    /* X1 = 0x11 << 24 | 0x44 << 16 | 0x66 << 8 | 0x88 */
    uint32_t expected_X1 = (0x11 << 24) | (0x44 << 16) | (0x66 << 8) | 0x88;
    ASSERT_EQ(X1, expected_X1, "X1 byte extraction incorrect");

    /* X2 = 0x99 << 24 | 0xCC << 16 | 0xEE << 8 | 0x00 */
    uint32_t expected_X2 = (0x99 << 24) | (0xCC << 16) | (0xEE << 8) | 0x00;
    ASSERT_EQ(X2, expected_X2, "X2 byte extraction incorrect");

    /* X3 = 0x01 << 24 | 0x04 << 16 | 0x06 << 8 | 0x08 */
    uint32_t expected_X3 = (0x01 << 24) | (0x04 << 16) | (0x06 << 8) | 0x08;
    ASSERT_EQ(X3, expected_X3, "X3 byte extraction incorrect");

    TEST_PASS();
}

/**
 * @brief Test bit reorganization with mixed bit patterns
 */
void test_bru_mixed_patterns(void) {
    TEST_START("Bit reorganization with mixed bit patterns");

    zuc256_state_t state;

    /* Create registers with interesting bit patterns */
    state.s[15] = (0x80 << 23) | 0x01;    /* High=0x80, Low=0x01 */
    state.s[14] = (0x7F << 23) | 0x80;    /* High=0x7F, Low=0x80 */
    state.s[13] = (0x00 << 23) | 0xFF;    /* High=0x00, Low=0xFF */
    state.s[12] = (0xFF << 23) | 0x00;    /* High=0xFF, Low=0x00 */

    state.s[11] = (0x55 << 23) | 0xAA;
    state.s[10] = (0xAA << 23) | 0x55;
    state.s[9]  = (0x33 << 23) | 0xCC;
    state.s[8]  = (0xCC << 23) | 0x33;

    state.s[7]  = (0x11 << 23) | 0x22;
    state.s[6]  = (0x22 << 23) | 0x11;
    state.s[5]  = (0x44 << 23) | 0x88;
    state.s[4]  = (0x88 << 23) | 0x44;

    state.s[3]  = (0x66 << 23) | 0x99;
    state.s[2]  = (0x99 << 23) | 0x66;
    state.s[1]  = (0x0F << 23) | 0xF0;
    state.s[0]  = (0xF0 << 23) | 0x0F;

    uint32_t X0, X1, X2, X3;
    int result = zuc256_bit_reorganization(&state, &X0, &X1, &X2, &X3);

    ASSERT_EQ(result, ZUC256_SUCCESS, "Function should succeed");

    /* Verify the expected patterns */
    uint32_t expected_X0 = (0x80 << 24) | (0x80 << 16) | (0xFF << 8) | 0x00;
    ASSERT_EQ(X0, expected_X0, "X0 mixed pattern incorrect");

    uint32_t expected_X1 = (0x55 << 24) | (0x55 << 16) | (0xCC << 8) | 0x33;
    ASSERT_EQ(X1, expected_X1, "X1 mixed pattern incorrect");

    uint32_t expected_X2 = (0x11 << 24) | (0x11 << 16) | (0x88 << 8) | 0x44;
    ASSERT_EQ(X2, expected_X2, "X2 mixed pattern incorrect");

    uint32_t expected_X3 = (0x66 << 24) | (0x66 << 16) | (0xF0 << 8) | 0x0F;
    ASSERT_EQ(X3, expected_X3, "X3 mixed pattern incorrect");

    TEST_PASS();
}

/* ============================================================================
 * Determinism Tests
 * ============================================================================ */

/**
 * @brief Test that bit reorganization is deterministic
 */
void test_bru_deterministic(void) {
    TEST_START("Bit reorganization determinism");

    zuc256_state_t state;

    /* Set some specific test values */
    for (int i = 0; i < 16; i++) {
        state.s[i] = ((i + 1) * 1000) & ZUC256_WORD_MASK;
    }

    uint32_t X0_1, X1_1, X2_1, X3_1;
    uint32_t X0_2, X1_2, X2_2, X3_2;

    int result1 = zuc256_bit_reorganization(&state, &X0_1, &X1_1, &X2_1, &X3_1);
    int result2 = zuc256_bit_reorganization(&state, &X0_2, &X1_2, &X2_2, &X3_2);

    ASSERT_EQ(result1, ZUC256_SUCCESS, "First call should succeed");
    ASSERT_EQ(result2, ZUC256_SUCCESS, "Second call should succeed");

    ASSERT_EQ(X0_1, X0_2, "X0 should be consistent");
    ASSERT_EQ(X1_1, X1_2, "X1 should be consistent");
    ASSERT_EQ(X2_1, X2_2, "X2 should be consistent");
    ASSERT_EQ(X3_1, X3_2, "X3 should be consistent");

    TEST_PASS();
}

/* ============================================================================
 * Test Runner
 * ============================================================================ */

int main(void) {
    printf("=================================================\n");
    printf("ZUC-256 Bit Reorganization (BRU) Unit Tests\n");
    printf("=================================================\n\n");

    /* Basic functionality tests */
    printf("Basic Functionality Tests:\n");
    printf("--------------------------\n");
    test_bru_simple_values();
    test_bru_zero_values();
    test_bru_max_values();
    printf("\n");

    /* Edge case tests */
    printf("Edge Case Tests:\n");
    printf("-----------------\n");
    test_bru_null_state();
    test_bru_null_outputs();
    printf("\n");

    /* Byte extraction tests */
    printf("Byte Extraction Tests:\n");
    printf("----------------------\n");
    test_bru_byte_extraction();
    test_bru_mixed_patterns();
    printf("\n");

    /* Determinism tests */
    printf("Determinism Tests:\n");
    printf("------------------\n");
    test_bru_deterministic();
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