/**
 * @file test_lfsr.c
 * @brief Unit tests for LFSR initialization (Task 3)
 *
 * This file tests the LFSR initialization functions:
 * - lfsr_init_base() - Base loading
 * - lfsr_load_iv() - IV loading into s[15]
 * - lfsr_add_iv_and_keyext() - IV addition with key extension
 * - zuc256_init() - Main initialization function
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
 * @brief Test: zuc256_init() with NULL parameters
 *
 * Verifies that zuc256_init() correctly rejects NULL pointers.
 */
static void test_null_parameters(void) {
    zuc256_state_t state;
    uint8_t key[ZUC256_KEY_SIZE] = {0};
    uint8_t iv[ZUC256_IV_SIZE] = {0};
    int result;

    TEST_START("NULL parameter handling");

    /* Test NULL key */
    result = zuc256_init(NULL, iv, &state);
    TEST_ASSERT(result == ZUC256_ERROR_NULL_PTR,
                "zuc256_init() rejects NULL key");

    /* Test NULL IV */
    result = zuc256_init(key, NULL, &state);
    TEST_ASSERT(result == ZUC256_ERROR_NULL_PTR,
                "zuc256_init() rejects NULL IV");

    /* Test NULL state */
    result = zuc256_init(key, iv, NULL);
    TEST_ASSERT(result == ZUC256_ERROR_NULL_PTR,
                "zuc256_init() rejects NULL state");

    TEST_END();
}

/**
 * @brief Test: zuc256_init() with valid parameters
 *
 * Verifies that zuc256_init() successfully initializes the cipher state.
 */
static void test_valid_initialization(void) {
    zuc256_state_t state;
    uint8_t key[ZUC256_KEY_SIZE];
    uint8_t iv[ZUC256_IV_SIZE];
    int result;
    int i;

    TEST_START("Valid initialization");

    /* Prepare test key and IV */
    for (i = 0; i < ZUC256_KEY_SIZE; i++) {
        key[i] = (uint8_t)i;
    }
    for (i = 0; i < ZUC256_IV_SIZE; i++) {
        iv[i] = (uint8_t)(i + 32);
    }

    /* Initialize state */
    memset(&state, 0xFF, sizeof(state));  /* Fill with garbage */
    result = zuc256_init(key, iv, &state);

    /* Verify return value */
    TEST_ASSERT(result == ZUC256_SUCCESS,
                "zuc256_init() returns ZUC256_SUCCESS");

    /* Verify initialized flag */
    TEST_ASSERT(state.initialized == 1,
                "state.initialized is set to 1");

    /* Verify FSM registers are zero (for Task 3) */
    TEST_ASSERT(state.R1 == 0,
                "state.R1 is initialized to 0");
    TEST_ASSERT(state.R2 == 0,
                "state.R2 is initialized to 0");

    /* Verify bit counter is zero */
    TEST_ASSERT(state.bitcount == 0,
                "state.bitcount is initialized to 0");

    TEST_END();
}

/**
 * @brief Test: LFSR base loading
 *
 * Verifies that LFSR registers are loaded with correct key bits and d constants.
 */
static void test_lfsr_base_loading(void) {
    zuc256_state_t state;
    uint8_t key[ZUC256_KEY_SIZE];
    uint8_t iv[ZUC256_IV_SIZE];
    int i;

    TEST_START("LFSR base loading");

    /* Prepare test key: 0x0001, 0x0203, 0x0405, ..., 0x1E1F (big-endian) */
    for (i = 0; i < ZUC256_KEY_SIZE; i++) {
        key[i] = (uint8_t)i;
    }
    memset(iv, 0, ZUC256_IV_SIZE);

    /* Initialize */
    zuc256_init(key, iv, &state);

    /* Verify s[0]: should have k_0 (0x0001) in bits [30:15], d_0 (0x64) in bits [14:8] */
    uint16_t k_0 = GET_U16_BE(key + 0);
    zuc256_word_t expected_s0 = ((zuc256_word_t)k_0 << 15) | ((zuc256_word_t)ZUC256_D[0] << 8);
    expected_s0 &= ZUC256_WORD_MASK;
    TEST_ASSERT(state.s[0] == expected_s0,
                "s[0] correctly loaded with k_0 and d_0");

    /* Verify s[1]: should have k_1 (0x0203) in bits [30:15], d_1 (0x43) in bits [14:8] */
    uint16_t k_1 = GET_U16_BE(key + 2);
    zuc256_word_t expected_s1 = ((zuc256_word_t)k_1 << 15) | ((zuc256_word_t)ZUC256_D[1] << 8);
    expected_s1 &= ZUC256_WORD_MASK;
    TEST_ASSERT(state.s[1] == expected_s1,
                "s[1] correctly loaded with k_1 and d_1");

    /* Verify s[15]: should have k_15 (0x1E1F) in bits [30:15], d_15 (0x5C) in bits [14:8] */
    uint16_t k_15 = GET_U16_BE(key + 30);
    zuc256_word_t expected_s15 = ((zuc256_word_t)k_15 << 15) | ((zuc256_word_t)ZUC256_D[15] << 8);
    expected_s15 &= ZUC256_WORD_MASK;
    TEST_ASSERT(state.s[15] == expected_s15,
                "s[15] correctly loaded with k_15 and d_15");

    /* Verify all s[i] are within 31-bit range */
    int all_valid = 1;
    for (i = 0; i < 16; i++) {
        if (state.s[i] > ZUC256_WORD_MASK) {
            all_valid = 0;
            break;
        }
    }
    TEST_ASSERT(all_valid == 1,
                "All LFSR registers are within 31-bit range");

    TEST_END();
}

/**
 * @brief Test: IV loading into s[15]
 *
 * Verifies that IV words are correctly loaded into s[15].
 */
static void test_iv_loading(void) {
    zuc256_state_t state;
    uint8_t key[ZUC256_KEY_SIZE];
    uint8_t iv[ZUC256_IV_SIZE];
    int i;

    TEST_START("IV loading into s[15]");

    /* Prepare test key and IV */
    memset(key, 0, ZUC256_KEY_SIZE);
    for (i = 0; i < ZUC256_IV_SIZE; i++) {
        iv[i] = (uint8_t)(i * 2 + 1);  /* 0x01, 0x03, 0x05, ..., 0x1F */
    }

    /* Initialize */
    zuc256_init(key, iv, &state);

    /* Extract IV_0 and IV_1 */
    uint16_t IV_0 = GET_U16_BE(iv + 0);  /* 0x0103 */
    uint16_t IV_1 = GET_U16_BE(iv + 2);  /* 0x0507 */

    /* Expected s[15] after base loading: k_15=0, d_15=0x5C, then OR in IV */
    zuc256_word_t expected_s15 = ((zuc256_word_t)0 << 15) | ((zuc256_word_t)ZUC256_D[15] << 8);
    expected_s15 |= ((zuc256_word_t)IV_0 << 8) | (zuc256_word_t)IV_1;
    expected_s15 &= ZUC256_WORD_MASK;

    TEST_ASSERT(state.s[15] == expected_s15,
                "s[15] correctly loaded with IV_0 and IV_1");

    TEST_END();
}

/**
 * @brief Test: IV addition with key extension
 *
 * Verifies that IV words and key extension words are correctly added to s[0]..s[10].
 */
static void test_iv_addition(void) {
    zuc256_state_t state;
    uint8_t key[ZUC256_KEY_SIZE];
    uint8_t iv[ZUC256_IV_SIZE];
    int i;

    TEST_START("IV addition with key extension");

    /* Prepare test key and IV with specific values */
    memset(key, 0, ZUC256_KEY_SIZE);
    for (i = 0; i < 24; i++) {  /* Set Key[0..23] to 1..24 */
        key[i] = (uint8_t)(i + 1);
    }
    memset(iv, 0, ZUC256_IV_SIZE);

    /* Initialize */
    zuc256_init(key, iv, &state);

    /* Verify s[0]: should have IV_2 added (from IV[4..5]) */
    uint16_t IV_2 = GET_U16_BE(iv + 4);
    zuc256_word_t base_s0 = ((zuc256_word_t)GET_U16_BE(key + 0) << 15) |
                            ((zuc256_word_t)ZUC256_D[0] << 8);
    base_s0 &= ZUC256_WORD_MASK;
    zuc256_word_t expected_s0 = (base_s0 + IV_2);
    if (expected_s0 >= ZUC256_WORD_MASK) {
        expected_s0 -= ZUC256_WORD_MASK;
    }
    expected_s0 &= ZUC256_WORD_MASK;
    TEST_ASSERT(state.s[0] == expected_s0,
                "s[0] correctly has IV_2 added");

    /* Verify s[6]: should have IV_8 added (from key extension Key[16..17]) */
    uint16_t IV_8 = GET_U16_BE(key + 16);
    zuc256_word_t base_s6 = ((zuc256_word_t)GET_U16_BE(key + 12) << 15) |
                            ((zuc256_word_t)ZUC256_D[6] << 8);
    base_s6 &= ZUC256_WORD_MASK;
    zuc256_word_t expected_s6 = (base_s6 + IV_8);
    if (expected_s6 >= ZUC256_WORD_MASK) {
        expected_s6 -= ZUC256_WORD_MASK;
    }
    expected_s6 &= ZUC256_WORD_MASK;
    TEST_ASSERT(state.s[6] == expected_s6,
                "s[6] correctly has IV_8 (key extension) added");

    /* Verify s[11]: should NOT have any IV added (only base loading) */
    zuc256_word_t expected_s11 = ((zuc256_word_t)GET_U16_BE(key + 22) << 15) |
                                 ((zuc256_word_t)ZUC256_D[11] << 8);
    expected_s11 &= ZUC256_WORD_MASK;
    TEST_ASSERT(state.s[11] == expected_s11,
                "s[11] has no IV addition (base loading only)");

    /* Verify s[15]: should have IV_0 and IV_1 loaded */
    uint16_t IV_0 = GET_U16_BE(iv + 0);
    uint16_t IV_1 = GET_U16_BE(iv + 2);
    zuc256_word_t base_s15 = ((zuc256_word_t)GET_U16_BE(key + 30) << 15) |
                             ((zuc256_word_t)ZUC256_D[15] << 8);
    base_s15 &= ZUC256_WORD_MASK;
    zuc256_word_t expected_s15 = base_s15 | ((zuc256_word_t)IV_0 << 8) | (zuc256_word_t)IV_1;
    expected_s15 &= ZUC256_WORD_MASK;
    TEST_ASSERT(state.s[15] == expected_s15,
                "s[15] correctly has IV_0 and IV_1 loaded");

    TEST_END();
}

/**
 * @brief Test: Modulo (2^31 - 1) reduction
 *
 * Verifies that the modulo reduction correctly handles wraparound.
 */
static void test_modulo_reduction(void) {
    zuc256_state_t state;
    uint8_t key[ZUC256_KEY_SIZE];
    uint8_t iv[ZUC256_IV_SIZE];
    int i;

    TEST_START("Modulo (2^31 - 1) reduction");

    /* Prepare key and IV that will cause wraparound */
    memset(key, 0xFF, ZUC256_KEY_SIZE);
    memset(iv, 0xFF, ZUC256_IV_SIZE);

    /* Initialize */
    zuc256_init(key, iv, &state);

    /* Verify that all s[i] are within 31-bit range */
    int all_valid = 1;
    for (i = 0; i < 16; i++) {
        if (state.s[i] > ZUC256_WORD_MASK) {
            printf("  INFO: s[%d] = 0x%08X exceeds mask\n", i, state.s[i]);
            all_valid = 0;
        }
    }
    TEST_ASSERT(all_valid == 1,
                "All LFSR registers are within 31-bit range after wraparound");

    TEST_END();
}

/**
 * @brief Main test runner
 */
int main(void) {
    printf("=================================================\n");
    printf("ZUC-256 LFSR Initialization Tests (Task 3)\n");
    printf("=================================================\n\n");

    /* Run all tests */
    test_null_parameters();
    test_valid_initialization();
    test_lfsr_base_loading();
    test_iv_loading();
    test_iv_addition();
    test_modulo_reduction();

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
