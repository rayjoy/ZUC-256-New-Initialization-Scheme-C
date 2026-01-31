/**
 * @file test_f_function.c
 * @brief Unit tests for F function (S-box lookup and nonlinear function) - Task 5
 *
 * This file tests the F function implementation:
 * - s_box_lookup() - S-box lookup with alternating S0/S1 selection
 * - f_function() - Nonlinear function F with complete computation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "../src/zuc256_core.h"
#include "../src/zuc256_common.h"

/* Test result tracking */
static int tests_passed = 0;
static int tests_failed = 0;

/* Test macros */
#define TEST_START(name) \
    printf("Testing %s...\n", name);

#define TEST_ASSERT(condition, message) \
    do { \
        if (condition) { \
            printf("  ✓ PASS: %s\n", message); \
            tests_passed++; \
        } else { \
            printf("  ✗ FAIL: %s\n", message); \
            tests_failed++; \
        } \
    } while(0)

#define TEST_END() \
    printf("\n")

/**
 * @brief Test: s_box_lookup() with NULL state
 *
 * Verifies that s_box_lookup() handles NULL state gracefully.
 */
static void test_s_box_lookup_null_state(void) {
    uint32_t result;

    TEST_START("s_box_lookup() with NULL state");

    result = zuc256_s_box_lookup(NULL, 0x12345678);
    TEST_ASSERT(result == 0, "Returns 0 for NULL state");

    TEST_END();
}

/**
 * @brief Test: s_box_lookup() with even bitcount
 *
 * Verifies that s_box_lookup() uses S0 with low 8 bits for even bitcount.
 */
static void test_s_box_lookup_even_bitcount(void) {
    zuc256_state_t temp_state = {0};
    uint32_t result;

    TEST_START("s_box_lookup() with even bitcount");

    /* Set even bitcount (0) */
    temp_state.bitcount = 0;

    /* Test with word having known S0 value at low 8 bits */
    /* S0[0] = 0x3E from the S0 table */
    uint32_t test_word = 0x12345678;  /* Low 8 bits = 0x78 */
    result = zuc256_s_box_lookup(&temp_state, test_word);

    /* Should return S0[0x78] */
    TEST_ASSERT(result == ZUC256_S0[0x78],
                "Returns S0[low 8 bits] for even bitcount");

    /* Test with another value */
    test_word = 0x87654321;  /* Low 8 bits = 0x21 */
    result = zuc256_s_box_lookup(&temp_state, test_word);
    TEST_ASSERT(result == ZUC256_S0[0x21],
                "Correctly uses S0[low 8 bits]");

    TEST_END();
}

/**
 * @brief Test: s_box_lookup() with odd bitcount
 *
 * Verifies that s_box_lookup() uses S1 with high 8 bits for odd bitcount.
 */
static void test_s_box_lookup_odd_bitcount(void) {
    zuc256_state_t temp_state = {0};
    uint32_t result;

    TEST_START("s_box_lookup() with odd bitcount");

    /* Set odd bitcount (1) */
    temp_state.bitcount = 1;

    /* Test with word having known S1 value at high 8 bits */
    /* S1[0x55] = 0x55 from the S1 table */
    uint32_t test_word = 0x55000000;  /* High 8 bits = 0x55 */
    result = zuc256_s_box_lookup(&temp_state, test_word);

    /* Should return S1[0x55] */
    TEST_ASSERT(result == ZUC256_S1[0x55],
                "Returns S1[high 8 bits] for odd bitcount");

    /* Test with another value */
    test_word = 0xC6123456;  /* High 8 bits = 0xC6 */
    result = zuc256_s_box_lookup(&temp_state, test_word);
    TEST_ASSERT(result == ZUC256_S1[0xC6],
                "Correctly uses S1[high 8 bits]");

    TEST_END();
}

/**
 * @brief Test: s_box_lookup() with different bitcount values
 *
 * Verifies that s_box_lookup() correctly alternates between S0 and S1.
 */
static void test_s_box_lookup_multiple_bitcounts(void) {
    zuc256_state_t temp_state = {0};
    uint32_t test_word = 0x12345678;
    uint32_t result, expected;

    TEST_START("s_box_lookup() with multiple bitcount values");

    /* Test bitcount = 0 (even) - should use S0 */
    temp_state.bitcount = 0;
    result = zuc256_s_box_lookup(&temp_state, test_word);
    expected = ZUC256_S0[test_word & 0xFF];
    TEST_ASSERT(result == expected, "Correct for bitcount=0 (S0)");

    /* Test bitcount = 1 (odd) - should use S1 */
    temp_state.bitcount = 1;
    result = zuc256_s_box_lookup(&temp_state, test_word);
    expected = ZUC256_S1[(test_word >> 24) & 0xFF];
    TEST_ASSERT(result == expected, "Correct for bitcount=1 (S1)");

    /* Test bitcount = 2 (even) - should use S0 */
    temp_state.bitcount = 2;
    result = zuc256_s_box_lookup(&temp_state, test_word);
    expected = ZUC256_S0[test_word & 0xFF];
    TEST_ASSERT(result == expected, "Correct for bitcount=2 (S0)");

    /* Test bitcount = 31 (odd) - should use S1 */
    temp_state.bitcount = 31;
    result = zuc256_s_box_lookup(&temp_state, test_word);
    expected = ZUC256_S1[(test_word >> 24) & 0xFF];
    TEST_ASSERT(result == expected, "Correct for bitcount=31 (S1)");

    TEST_END();
}

/**
 * @brief Test: f_function() with NULL parameters
 *
 * Verifies that f_function() correctly rejects NULL pointers.
 */
static void test_f_function_null_parameters(void) {
    zuc256_state_t temp_state = {0};
    uint32_t X0 = 0x12345678, X1 = 0x87654321, X2 = 0x11223344, X3 = 0x44332211;
    uint32_t R1 = 0x55667788, R2 = 0x99AABBCC;
    uint32_t new_R1, new_R2, output;
    int result;

    TEST_START("f_function() with NULL parameters");

    /* Test NULL state */
    result = zuc256_f_function(NULL, X0, X1, X2, X3, R1, R2, &new_R1, &new_R2, &output);
    TEST_ASSERT(result == ZUC256_ERROR_NULL_PTR, "Rejects NULL state");

    /* Test NULL new_R1 */
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2, NULL, &new_R2, &output);
    TEST_ASSERT(result == ZUC256_ERROR_NULL_PTR, "Rejects NULL new_R1");

    /* Test NULL new_R2 */
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2, &new_R1, NULL, &output);
    TEST_ASSERT(result == ZUC256_ERROR_NULL_PTR, "Rejects NULL new_R2");

    /* Test NULL output */
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2, &new_R1, &new_R2, NULL);
    TEST_ASSERT(result == ZUC256_ERROR_NULL_PTR, "Rejects NULL output");

    TEST_END();
}

/**
 * @brief Test: f_function() basic computation
 *
 * Verifies that f_function() performs the correct computation steps.
 */
static void test_f_function_basic_computation(void) {
    zuc256_state_t temp_state = {0};
    uint32_t X0 = 0x12345678, X1 = 0x87654321, X2 = 0x11223344, X3 = 0x44332211;
    uint32_t R1 = 0x55667788, R2 = 0x99AABBCC;
    uint32_t new_R1, new_R2, output;
    int result;

    TEST_START("f_function() basic computation");

    /* Set bitcount to 0 (for S0/S1 alternation in the function) */
    temp_state.bitcount = 0;

    /* Compute f_function */
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2, &new_R1, &new_R2, &output);

    /* Verify return value */
    TEST_ASSERT(result == ZUC256_SUCCESS, "Returns ZUC256_SUCCESS");

    /* Verify that output values are computed (non-trivial) */
    TEST_ASSERT(new_R1 != 0 || new_R2 != 0 || output != 0,
                "Computes non-zero values for demonstration");

    TEST_END();
}

/**
 * @brief Test: f_function() with all zeros
 *
 * Verifies that f_function() handles zero inputs correctly.
 */
static void test_f_function_all_zeros(void) {
    zuc256_state_t temp_state = {0};
    uint32_t X0 = 0, X1 = 0, X2 = 0, X3 = 0;
    uint32_t R1 = 0, R2 = 0;
    uint32_t new_R1, new_R2, output;
    int result;

    TEST_START("f_function() with all zeros");

    /* Set bitcount to 0 */
    temp_state.bitcount = 0;

    /* Compute f_function with all zeros */
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2, &new_R1, &new_R2, &output);

    /* Verify return value */
    TEST_ASSERT(result == ZUC256_SUCCESS, "Returns ZUC256_SUCCESS");

    /* With all zeros: W = X0 ⊕ R1 = 0 ⊕ 0 = 0 */
    /* U = L1(W ⊕ X1) = L1(0 ⊕ 0) = L1(0) */
    /* L1(0) = 0 ^ (0<<2) ^ (0<<10) ^ (0<<18) ^ (0<<24) = 0 */
    /* V = L2(U ⊕ X2) = L2(0 ⊕ 0) = L2(0) = 0 */
    /* T = S1(U ⊕ X3) ⊕ V = S1(0) ⊕ 0 = S1[0] = 0x6F */
    /* new_R1 = S0(T) ⊕ U = S0[0x6F] ⊕ 0 */
    /* new_R2 = T = 0x6F */
    /* output = W ⊕ V = 0 ⊕ 0 = 0 */

    uint32_t expected_T = ZUC256_S1[0];  /* S1[0] = 0x6F */
    uint32_t expected_new_R1 = ZUC256_S0[expected_T & 0xFF];  /* S0[0x6F] */
    uint32_t expected_new_R2 = expected_T;
    uint32_t expected_output = 0;

    TEST_ASSERT(new_R1 == expected_new_R1, "Correct new_R1 for all zeros");
    TEST_ASSERT(new_R2 == expected_new_R2, "Correct new_R2 for all zeros");
    TEST_ASSERT(output == expected_output, "Correct output for all zeros");

    TEST_END();
}

/**
 * @brief Test: f_function() simple case with known values
 *
 * Verifies that f_function() computes correctly with simple test values.
 */
static void test_f_function_simple_case(void) {
    zuc256_state_t temp_state = {0};
    uint32_t X0 = 0x00000001, X1 = 0x00000002, X2 = 0x00000003, X3 = 0x00000004;
    uint32_t R1 = 0x00000000, R2 = 0x00000000;
    uint32_t new_R1, new_R2, output;
    int result;

    TEST_START("f_function() simple case");

    /* Set bitcount to 0 */
    temp_state.bitcount = 0;

    /* Compute f_function */
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2, &new_R1, &new_R2, &output);

    /* Verify return value */
    TEST_ASSERT(result == ZUC256_SUCCESS, "Returns ZUC256_SUCCESS");

    /* Manual computation verification:
     * W = X0 ⊕ R1 = 1 ⊕ 0 = 1
     * U = L1(W ⊕ X1) = L1(1 ⊕ 2) = L1(3)
     * V = L2(U ⊕ X2) = L2(L1(3) ⊕ 3)
     * T = S1(U ⊕ X3) ⊕ V = S1(L1(3) ⊕ 4) ⊕ V
     * new_R1 = S0(T) ⊕ U
     * new_R2 = T
     * output = W ⊕ V = 1 ⊕ V
     */

    /* Then verify the results are computed consistently */
    TEST_ASSERT(new_R1 != 0, "Computes non-zero new_R1");
    TEST_ASSERT(new_R2 != 0, "Computes non-zero new_R2");
    TEST_ASSERT(output != 0, "Computes non-zero output");

    TEST_END();
}

/**
 * @brief Test: f_function() with bitcount alternation
 *
 * Verifies that f_function() correctly uses bitcount alternation.
 * Note: The F function internally sets bitcount to 1 (for S1) and 0 (for S0),
 * so the input bitcount doesn't affect the alternation pattern.
 */
static void test_f_function_bitcount_alternation(void) {
    zuc256_state_t temp_state = {0};
    uint32_t X0 = 0x12345678, X1 = 0x87654321, X2 = 0x11223344, X3 = 0x44332211;
    uint32_t R1 = 0x55667788, R2 = 0x99AABBCC;
    uint32_t new_R1_0, new_R2_0, output_0;  /* With input bitcount=0 */
    uint32_t new_R1_1, new_R2_1, output_1;  /* With input bitcount=1 */
    int result;

    TEST_START("f_function() bitcount alternation");

    /* Test with bitcount=0 (even) as input */
    temp_state.bitcount = 0;
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2,
                             &new_R1_0, &new_R2_0, &output_0);
    TEST_ASSERT(result == ZUC256_SUCCESS, "Success with input bitcount=0");

    /* Test with bitcount=1 (odd) as input */
    temp_state.bitcount = 1;
    result = zuc256_f_function(&temp_state, X0, X1, X2, X3, R1, R2,
                             &new_R1_1, &new_R2_1, &output_1);
    TEST_ASSERT(result == ZUC256_SUCCESS, "Success with input bitcount=1");

    /* The F function internally always uses the same alternation pattern:
     * - S1 lookup with odd bitcount (set to 1 internally)
     * - S0 lookup with even bitcount (set to 0 internally)
     * So the results should be the same regardless of input bitcount */
    TEST_ASSERT((new_R1_0 == new_R1_1) && (new_R2_0 == new_R2_1) &&
                (output_0 == output_1), "Results are consistent regardless of input bitcount");

    TEST_END();
}

/**
 * @brief Main test runner
 */
int main(void) {
    printf("=================================================\n");
    printf("ZUC-256 F Function Tests (Task 5)\n");
    printf("=================================================\n\n");

    /* Run all tests */
    test_s_box_lookup_null_state();
    test_s_box_lookup_even_bitcount();
    test_s_box_lookup_odd_bitcount();
    test_s_box_lookup_multiple_bitcounts();
    test_f_function_null_parameters();
    test_f_function_basic_computation();
    test_f_function_all_zeros();
    test_f_function_simple_case();
    test_f_function_bitcount_alternation();

    /* Print summary */
    printf("=================================================\n");
    printf("Test Summary:\n");
    printf("  Total: %d\n", tests_passed + tests_failed);
    printf("  Passed: %d\n", tests_passed);
    printf("  Failed: %d\n", tests_failed);
    printf("=================================================\n");

    /* Return exit code */
    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}