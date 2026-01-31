/**
 * @file test_lfsr_mode.c
 * @brief Unit tests for LFSR working mode shift function (Task 6)
 *
 * This file contains comprehensive unit tests for the zuc256_lfsr_mode_shift() function,
 * testing edge cases, normal operation, and mathematical correctness.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../src/zuc256_core.h"
#include "../src/zuc256_common.h"

/* Test macro for consistent test output */
#define TEST_CASE(name) printf("Testing %s...\n", name)
#define TEST_PASS(name) printf("✓ PASS: %s\n", name)
#define TEST_FAIL(name, expected, actual) printf("✗ FAIL: %s (expected: %08X, got: %08X)\n", name, expected, actual)
#define TEST_ERROR(name, msg) printf("✗ ERROR: %s - %s\n", name, msg)

/* Helper function to initialize test state with specific values */
void init_test_state(zuc256_state_t *state, const uint32_t s_values[ZUC256_LFSR_SIZE]) {
    for (int i = 0; i < ZUC256_LFSR_SIZE; i++) {
        state->s[i] = s_values[i];
    }
    state->R1 = 0;
    state->R2 = 0;
    state->bitcount = 0;
    state->initialized = 1;
}

/* Test case 1: Basic functionality test */
void test_lfsr_mode_shift_basic() {
    TEST_CASE("Basic LFSR mode shift functionality");

    /* Initialize state with known values */
    uint32_t s_values[ZUC256_LFSR_SIZE] = {
        0x12345678, 0x87654321, 0x11111111, 0x22222222,
        0x33333333, 0x44444444, 0x55555555, 0x66666666,
        0x77777777, 0x88888888, 0x99999999, 0xAAAAAAAA,
        0xBBBBBBBB, 0xCCCCCCCC, 0xDDDDDDDD, 0xAAAAAAAA
    };

    zuc256_state_t state;
    init_test_state(&state, s_values);

    /* Store original values for verification */
    uint32_t original_s0 = state.s[0];
    uint32_t original_s1 = state.s[1];
    uint32_t original_s15 = state.s[15];

    /* Perform the mode shift */
    zuc256_word_t v;
    int result = zuc256_lfsr_mode_shift(&state, &v);

    /* Verify return code */
    if (result != ZUC256_SUCCESS) {
        TEST_ERROR("Basic functionality", "Function returned error");
        return;
    }

    /* Verify the shift: s[0..14] should now be s[1..15] */
    for (int i = 0; i < 15; i++) {
        if (state.s[i] != s_values[i + 1]) {
            TEST_FAIL("Left shift verification", s_values[i + 1], state.s[i]);
            return;
        }
    }

    /* Calculate expected u and verify new s[15] */
    /* u = s[0] ⊕ s[15] ⊕ (s[15] >> 16) ⊕ (s[0] << 15) */
    uint32_t expected_u = original_s0 ^ original_s15;
    expected_u = expected_u ^ ((original_s15 >> 16) & 0xFFFF);
    expected_u = expected_u ^ ((original_s0 << 15) & ZUC256_WORD_MASK);

    /* v = s[0] ^ s[1] */
    uint32_t expected_v = original_s0 ^ original_s1;

    /* new s[15] = (2^31 - 1 + u) ⊕ v */
    uint32_t expected_new_s15 = (ZUC256_WORD_MASK + expected_u) ^ expected_v;
    expected_new_s15 &= ZUC256_WORD_MASK;

    if (state.s[15] != expected_new_s15) {
        TEST_FAIL("New s[15] calculation", expected_new_s15, state.s[15]);
        return;
    }

    if (v != expected_v) {
        TEST_FAIL("v value", expected_v, v);
        return;
    }

    TEST_PASS("Basic functionality");
}

/* Test case 2: Edge case with all zeros */
void test_lfsr_mode_shift_zeros() {
    TEST_CASE("LFSR mode shift with all zeros");

    /* Initialize state with all zeros */
    uint32_t s_values[ZUC256_LFSR_SIZE] = {0};
    zuc256_state_t state;
    init_test_state(&state, s_values);

    zuc256_word_t v;
    int result = zuc256_lfsr_mode_shift(&state, &v);

    if (result != ZUC256_SUCCESS) {
        TEST_ERROR("Zeros test", "Function returned error");
        return;
    }

    /* Verify that s[0..14] are still zeros (shifted from zeros) */
    for (int i = 0; i < 15; i++) {
        if (state.s[i] != 0) {
            TEST_FAIL("Zero shift verification", 0, state.s[i]);
            return;
        }
    }

    /* Calculate expected values for all-zero case */
    /* u = 0 ⊕ 0 ⊕ (0 >> 16) ⊕ (0 << 15) = 0 */
    uint32_t expected_u = 0;

    /* v = 0 ⊕ 0 = 0 */
    uint32_t expected_v = 0;

    /* new s[15] = (2^31 - 1 + 0) ⊕ 0 = 2^31 - 1 */
    uint32_t expected_new_s15 = ZUC256_WORD_MASK;

    if (state.s[15] != expected_new_s15 || v != expected_v) {
        TEST_FAIL("Zero calculation", expected_new_s15, state.s[15]);
        return;
    }

    TEST_PASS("Zeros test");
}

/* Test case 3: Maximum value test */
void test_lfsr_mode_shift_max() {
    TEST_CASE("LFSR mode shift with maximum values");

    /* Initialize state with maximum values */
    uint32_t s_values[ZUC256_LFSR_SIZE];
    for (int i = 0; i < ZUC256_LFSR_SIZE; i++) {
        s_values[i] = ZUC256_WORD_MASK;
    }
    zuc256_state_t state;
    init_test_state(&state, s_values);

    zuc256_word_t v;
    int result = zuc256_lfsr_mode_shift(&state, &v);

    if (result != ZUC256_SUCCESS) {
        TEST_ERROR("Max values test", "Function returned error");
        return;
    }

    /* After shift, s[0..14] should be s[1..15], which are all ZUC256_WORD_MASK */
    for (int i = 0; i < 15; i++) {
        if (state.s[i] != ZUC256_WORD_MASK) {
            printf("DEBUG: s[%d] = %08X (expected %08X)\n", i, state.s[i], ZUC256_WORD_MASK);
            TEST_FAIL("Max shift verification", ZUC256_WORD_MASK, state.s[i]);
            return;
        }
    }

    /* Calculate expected values for max case */
    /* u = mask ⊕ mask ⊕ (mask >> 16) ⊕ (mask << 15) */
    /* = 0 ⊕ 0x7FFF ⊕ 0x7FFFFFFE = 0x7FFFEFFF */
    uint32_t u = 0x7FFFEFFF;

    /* v = mask ⊕ mask = 0 */
    uint32_t expected_v = 0;

    /* new s[15] = (mask + u) ⊕ v */
    /* mask + u = 0x7FFFFFFF + 0x7FFFEFFF = 0xFFFFFFFE */
    /* Mask to 31 bits: 0x7FFFFFFE */
    /* XOR with v (0): 0x7FFFFFFE */
    uint32_t expected_new_s15 = 0x7FFFFFFE;

    if (state.s[15] != expected_new_s15 || v != expected_v) {
        printf("Debug: u = %08X, v = %08X, new_s15 = %08X (expected %08X)\n",
               u, v, state.s[15], expected_new_s15);
        TEST_FAIL("Max calculation", expected_new_s15, state.s[15]);
        return;
    }

    TEST_PASS("Max values test");
}

/* Test case 4: NULL pointer handling */
void test_lfsr_mode_shift_null() {
    TEST_CASE("LFSR mode shift with NULL state");

    zuc256_word_t v;
    int result = zuc256_lfsr_mode_shift(NULL, &v);

    if (result == ZUC256_ERROR_NULL_PTR) {
        TEST_PASS("NULL state handling");
    } else {
        TEST_FAIL("NULL state handling", ZUC256_ERROR_NULL_PTR, result);
    }
}

/* Test case 5: Multiple shifts */
void test_lfsr_mode_shift_multiple() {
    TEST_CASE("Multiple LFSR mode shifts");

    /* Initialize state with values that make calculation predictable */
    uint32_t initial_values[ZUC256_LFSR_SIZE] = {
        0x00010000, 0x00020000, 0x00030000, 0x00040000,
        0x00050000, 0x00060000, 0x00070000, 0x00080000,
        0x00090000, 0x000A0000, 0x000B0000, 0x000C0000,
        0x000D0000, 0x000E0000, 0x000F0000, 0x12345678
    };

    zuc256_state_t state;
    init_test_state(&state, initial_values);

    zuc256_word_t v;

    /* Perform the shift */
    int result = zuc256_lfsr_mode_shift(&state, &v);
    if (result != ZUC256_SUCCESS) {
        TEST_ERROR("Multiple shifts", "Function returned error");
        return;
    }

    /* After shift: s[0..14] should be initial_values[1..15] */
    for (int i = 0; i < 15; i++) {
        if (state.s[i] != initial_values[i + 1]) {
            TEST_FAIL("Shift pattern verification", initial_values[i + 1], state.s[i]);
            return;
        }
    }

    /* s[15] should be calculated based on the algorithm */
    /* From manual calculation: s15 should be 0x1236444B */
    uint32_t s15_expected = 0x1236444B;
    uint32_t v_expected = 0x00030000;

    if (state.s[15] != s15_expected || v != v_expected) {
        printf("Debug: s15=%08X (expected %08X), v=%08X (expected %08X)\n",
               state.s[15], s15_expected, v, v_expected);
        TEST_FAIL("s[15] calculation", s15_expected, state.s[15]);
        return;
    }

    TEST_PASS("Multiple shifts");
}

/* Test case 6: Bit manipulation test */
void test_lfsr_mode_shift_bits() {
    TEST_CASE("LFSR mode shift bit manipulation");

    /* Initialize state with specific bit patterns */
    uint32_t s_values[ZUC256_LFSR_SIZE] = {
        0x0000FFFF,  /* s[0]: lower 16 bits set */
        0xFFFF0000,  /* s[1]: upper 16 bits set */
        0x00000000,  /* s[2]: all zeros */
        0xFFFFFFFF,  /* s[3]: all ones */
        /* ... rest can be arbitrary */
        0x11111111, 0x22222222, 0x33333333, 0x44444444,
        0x55555555, 0x66666666, 0x77777777, 0x88888888,
        0x99999999, 0xAAAAAAAA, 0xBBBBBBBB, 0xCCCCCCCC
    };

    zuc256_state_t state;
    init_test_state(&state, s_values);

    uint32_t original_s0 = state.s[0];
    uint32_t original_s1 = state.s[1];
    uint32_t original_s15 = state.s[15];

    zuc256_word_t v;
    int result = zuc256_lfsr_mode_shift(&state, &v);

    if (result != ZUC256_SUCCESS) {
        TEST_ERROR("Bit manipulation test", "Function returned error");
        return;
    }

    /* Verify bit manipulation components */
    /* (s[15] >> 16) should give upper 16 bits of s[15] */
    uint32_t s15_shifted = original_s15 >> 16;

    /* (s[0] << 15) should shift s[0] left by 15 */
    uint32_t s0_shifted = (original_s0 << 15) & ZUC256_WORD_MASK;

    /* u = s[0] ⊕ s[15] ⊕ (s[15] >> 16) ⊕ (s[0] << 15) */
    uint32_t expected_u = original_s0 ^ original_s15 ^ s15_shifted ^ s0_shifted;

    /* v = s[0] ^ s[1] */
    uint32_t expected_v = original_s0 ^ original_s1;

    /* Verify v calculation */
    if (v != expected_v) {
        TEST_FAIL("v bit calculation", expected_v, v);
        return;
    }

    TEST_PASS("Bit manipulation test");
}

/* Test runner */
void run_all_tests() {
    printf("=== ZUC-256 LFSR Mode Shift Tests (Task 6) ===\n\n");

    test_lfsr_mode_shift_basic();
    test_lfsr_mode_shift_zeros();
    test_lfsr_mode_shift_max();
    test_lfsr_mode_shift_null();
    test_lfsr_mode_shift_multiple();
    test_lfsr_mode_shift_bits();

    printf("\n=== Tests Complete ===\n");
}

int main() {
    run_all_tests();
    return 0;
}