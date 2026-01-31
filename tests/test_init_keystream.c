/**
 * @file test_init_keystream.c
 * @brief Tests for Task 7 (49-round initialization) and Task 8 (keystream generation)
 *
 * This test file verifies:
 * - Task 7: Complete 49-round initialization process
 * - Task 8: Keystream generation functionality
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/zuc256_core.h"

/* Test result tracking */
static int tests_passed = 0;
static int tests_failed = 0;

/* Test macros */
#define TEST_ASSERT(condition, test_name) \
    do { \
        if (condition) { \
            printf("  PASS: %s\n", test_name); \
            tests_passed++; \
        } else { \
            printf("  FAIL: %s\n", test_name); \
            tests_failed++; \
        } \
    } while(0)

/* ============================================================================
 * Test Helper Functions
 * ============================================================================ */

/**
 * @brief Print hex dump of data
 */
static void print_hex(const char *label, const uint8_t *data, size_t len) {
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++) {
        printf("%02X", data[i]);
    }
    printf("\n");
}

/**
 * @brief Print hex dump of 32-bit words
 */
static void print_words(const char *label, const uint32_t *data, size_t len) {
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++) {
        printf("%08X ", data[i]);
    }
    printf("\n");
}

/* ============================================================================
 * Task 7: 49-Round Initialization Tests
 * ============================================================================ */

/**
 * @brief Test 1: Basic initialization completes successfully
 */
static void test_init_basic(void) {
    printf("\n=== Task 7 Test 1: Basic Initialization ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};

    /* Initialize with all zeros */
    int ret = zuc256_init(key, iv, &state);

    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization returns SUCCESS");
    TEST_ASSERT(state.initialized == 1, "State is marked as initialized");
}

/**
 * @brief Test 2: Initialization with specific key/IV values
 */
static void test_init_with_values(void) {
    printf("\n=== Task 7 Test 2: Initialization with Values ===\n");

    zuc256_state_t state;

    /* Test key: 0x00, 0x01, 0x02, ..., 0x1F */
    uint8_t key[32];
    for (int i = 0; i < 32; i++) {
        key[i] = (uint8_t)i;
    }

    /* Test IV: 0xFF, 0xFE, ..., 0xF0 */
    uint8_t iv[16];
    for (int i = 0; i < 16; i++) {
        iv[i] = (uint8_t)(0xFF - i);
    }

    print_hex("Key", key, 32);
    print_hex("IV", iv, 16);

    /* Initialize */
    int ret = zuc256_init(key, iv, &state);

    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization with specific values succeeds");
    TEST_ASSERT(state.initialized == 1, "State is initialized");

    /* Verify FSM registers are non-zero (due to 49 rounds) */
    printf("  R1 after init: 0x%08X\n", state.R1);
    printf("  R2 after init: 0x%08X\n", state.R2);

    /* Note: We can't assert specific values without test vectors,
     * but we can verify they changed from initial zero value */
}

/**
 * @brief Test 3: Initialization NULL pointer checks
 */
static void test_init_null_pointers(void) {
    printf("\n=== Task 7 Test 3: NULL Pointer Checks ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};

    /* Test NULL key */
    int ret = zuc256_init(NULL, iv, &state);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "NULL key returns error");

    /* Test NULL IV */
    ret = zuc256_init(key, NULL, &state);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "NULL IV returns error");

    /* Test NULL state */
    ret = zuc256_init(key, iv, NULL);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "NULL state returns error");
}

/**
 * @brief Test 4: Verify LFSR state after initialization
 */
static void test_init_lfsr_state(void) {
    printf("\n=== Task 7 Test 4: LFSR State Verification ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};

    /* Initialize */
    int ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization succeeds");

    /* Print LFSR state for visual inspection */
    printf("  LFSR state after 49 rounds:\n");
    for (int i = 0; i < 16; i++) {
        printf("    s[%2d] = 0x%08X\n", i, state.s[i]);
    }

    /* All registers should be 31-bit (masked) */
    for (int i = 0; i < 16; i++) {
        TEST_ASSERT((state.s[i] & ~ZUC256_WORD_MASK) == 0,
                   "LFSR registers are 31-bit");
    }
}

/**
 * @brief Test 5: Different keys produce different states
 */
static void test_init_different_keys(void) {
    printf("\n=== Task 7 Test 5: Different Keys Produce Different States ===\n");

    zuc256_state_t state1, state2;
    uint8_t key1[32] = {0};
    uint8_t key2[32] = {0};
    uint8_t iv[16] = {0};

    /* Set different keys - change key[1] to affect k_0 (first 16-bit key word) */
    key1[0] = 0x00;
    key1[1] = 0x00;
    key2[0] = 0x00;
    key2[1] = 0xFF;  /* This changes the first 16-bit key word */

    /* Initialize both */
    zuc256_init(key1, iv, &state1);
    zuc256_init(key2, iv, &state2);

    /* Compare FSM registers */
    printf("  State1 R1: 0x%08X, R2: 0x%08X\n", state1.R1, state1.R2);
    printf("  State2 R1: 0x%08X, R2: 0x%08X\n", state2.R1, state2.R2);

    /* At least one FSM register should be different */
    int states_different = (state1.R1 != state2.R1) || (state1.R2 != state2.R2);
    TEST_ASSERT(states_different, "Different keys produce different states");
}

/* ============================================================================
 * Task 8: Keystream Generation Tests
 * ============================================================================ */

/**
 * @brief Test 6: Basic keystream generation
 */
static void test_keystream_basic(void) {
    printf("\n=== Task 8 Test 6: Basic Keystream Generation ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream[4];

    /* Initialize */
    int ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization succeeds");

    /* Generate 4 words (128 bits) of keystream */
    ret = zuc256_generate_keystream(&state, keystream, 4);

    TEST_ASSERT(ret == ZUC256_SUCCESS, "Keystream generation succeeds");

    /* Print generated keystream */
    print_words("Keystream", keystream, 4);

    /* Verify state is still valid */
    TEST_ASSERT(state.initialized == 1, "State remains initialized after generation");
}

/**
 * @brief Test 7: Keystream generation NULL pointer checks
 */
static void test_keystream_null_pointers(void) {
    printf("\n=== Task 8 Test 7: NULL Pointer Checks ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream[4];

    /* Initialize */
    zuc256_init(key, iv, &state);

    /* Test NULL state */
    int ret = zuc256_generate_keystream(NULL, keystream, 4);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "NULL state returns error");

    /* Test NULL output */
    ret = zuc256_generate_keystream(&state, NULL, 4);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "NULL output returns error");

    /* Test zero words */
    ret = zuc256_generate_keystream(&state, keystream, 0);
    TEST_ASSERT(ret == ZUC256_ERROR_INVALID_SIZE, "Zero words returns error");
}

/**
 * @brief Test 8: Keystream generation without initialization
 */
static void test_keystream_not_initialized(void) {
    printf("\n=== Task 8 Test 8: Generation Without Initialization ===\n");

    zuc256_state_t state;
    uint32_t keystream[4];

    /* Don't initialize state */
    state.initialized = 0;

    /* Try to generate keystream */
    int ret = zuc256_generate_keystream(&state, keystream, 4);

    TEST_ASSERT(ret == ZUC256_ERROR_INVALID_STATE,
               "Generation without initialization returns error");
}

/**
 * @brief Test 9: Generate large keystream
 */
static void test_keystream_large(void) {
    printf("\n=== Task 8 Test 9: Large Keystream Generation ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream[32];  /* 1024 bits */

    /* Initialize */
    int ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization succeeds");

    /* Generate 32 words (1024 bits) */
    ret = zuc256_generate_keystream(&state, keystream, 32);

    TEST_ASSERT(ret == ZUC256_SUCCESS, "Large keystream generation succeeds");

    /* Print first and last words for verification */
    printf("  First word: 0x%08X\n", keystream[0]);
    printf("  Last word: 0x%08X\n", keystream[31]);
}

/**
 * @brief Test 10: Keystream uniqueness
 */
static void test_keystream_uniqueness(void) {
    printf("\n=== Task 8 Test 10: Keystream Uniqueness ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream1[8], keystream2[8];

    /* Initialize */
    zuc256_init(key, iv, &state);

    /* Generate first 8 words */
    zuc256_generate_keystream(&state, keystream1, 8);

    /* Generate next 8 words */
    zuc256_generate_keystream(&state, keystream2, 8);

    /* Compare the two blocks */
    int blocks_equal = 1;
    for (int i = 0; i < 8; i++) {
        if (keystream1[i] != keystream2[i]) {
            blocks_equal = 0;
            break;
        }
    }

    TEST_ASSERT(!blocks_equal, "Consecutive keystream blocks are different");

    printf("  Block 1 first word: 0x%08X\n", keystream1[0]);
    printf("  Block 2 first word: 0x%08X\n", keystream2[0]);
}

/**
 * @brief Test 11: Different keys produce different keystreams
 */
static void test_keystream_different_keys(void) {
    printf("\n=== Task 8 Test 11: Different Keys Produce Different Keystreams ===\n");

    zuc256_state_t state1, state2;
    uint8_t key1[32] = {0};
    uint8_t key2[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream1[4], keystream2[4];

    /* Set different keys - change key[1] to affect k_0 (first 16-bit key word) */
    key1[0] = 0x00;
    key1[1] = 0x00;
    key2[0] = 0x00;
    key2[1] = 0xFF;  /* This changes the first 16-bit key word */

    /* Initialize both */
    zuc256_init(key1, iv, &state1);
    zuc256_init(key2, iv, &state2);

    /* Generate keystreams */
    zuc256_generate_keystream(&state1, keystream1, 4);
    zuc256_generate_keystream(&state2, keystream2, 4);

    /* Compare keystreams */
    int keystreams_equal = 1;
    for (int i = 0; i < 4; i++) {
        if (keystream1[i] != keystream2[i]) {
            keystreams_equal = 0;
            break;
        }
    }

    TEST_ASSERT(!keystreams_equal, "Different keys produce different keystreams");

    printf("  Keystream1 with key[0]=0x00: %08X %08X\n", keystream1[0], keystream1[1]);
    printf("  Keystream2 with key[0]=0xFF: %08X %08X\n", keystream2[0], keystream2[1]);
}

/**
 * @brief Test 12: Different IVs produce different keystreams
 */
static void test_keystream_different_ivs(void) {
    printf("\n=== Task 8 Test 12: Different IVs Produce Different Keystreams ===\n");

    zuc256_state_t state1, state2;
    uint8_t key[32] = {0};
    uint8_t iv1[16] = {0};
    uint8_t iv2[16] = {0};
    uint32_t keystream1[4], keystream2[4];

    /* Set different IVs */
    iv1[0] = 0x00;
    iv2[0] = 0xFF;

    /* Initialize both */
    zuc256_init(key, iv1, &state1);
    zuc256_init(key, iv2, &state2);

    /* Generate keystreams */
    zuc256_generate_keystream(&state1, keystream1, 4);
    zuc256_generate_keystream(&state2, keystream2, 4);

    /* Compare keystreams */
    int keystreams_equal = 1;
    for (int i = 0; i < 4; i++) {
        if (keystream1[i] != keystream2[i]) {
            keystreams_equal = 0;
            break;
        }
    }

    TEST_ASSERT(!keystreams_equal, "Different IVs produce different keystreams");

    printf("  Keystream1 with IV[0]=0x00: %08X %08X\n", keystream1[0], keystream1[1]);
    printf("  Keystream2 with IV[0]=0xFF: %08X %08X\n", keystream2[0], keystream2[1]);
}

/* ============================================================================
 * Integration Tests
 * ============================================================================ */

/**
 * @brief Test 13: Clear state and reinitialize
 */
static void test_state_clear_and_reinit(void) {
    printf("\n=== Integration Test 13: Clear State and Reinitialize ===\n");

    zuc256_state_t state;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream1[4], keystream2[4];

    /* Initialize and generate keystream */
    zuc256_init(key, iv, &state);
    zuc256_generate_keystream(&state, keystream1, 4);

    /* Clear state */
    zuc256_state_clear(&state);
    TEST_ASSERT(state.initialized == 0, "State is cleared");

    /* Reinitialize and generate keystream */
    zuc256_init(key, iv, &state);
    zuc256_generate_keystream(&state, keystream2, 4);

    /* Keystreams should be identical (same key/IV) */
    int keystreams_equal = 1;
    for (int i = 0; i < 4; i++) {
        if (keystream1[i] != keystream2[i]) {
            keystreams_equal = 0;
            break;
        }
    }

    TEST_ASSERT(keystreams_equal, "Reinitialized state produces same keystream");

    printf("  First keystream:  %08X %08X\n", keystream1[0], keystream1[1]);
    printf("  Second keystream: %08X %08X\n", keystream2[0], keystream2[1]);
}

/* ============================================================================
 * Main Test Runner
 * ============================================================================ */

int main(void) {
    printf("========================================\n");
    printf("ZUC-256 Task 7 & 8 Tests\n");
    printf("Task 7: 49-Round Initialization\n");
    printf("Task 8: Keystream Generation\n");
    printf("========================================\n");

    /* Task 7: Initialization Tests */
    printf("\n");
    printf("========================================\n");
    printf("TASK 7: 49-ROUND INITIALIZATION TESTS\n");
    printf("========================================\n");
    test_init_basic();
    test_init_with_values();
    test_init_null_pointers();
    test_init_lfsr_state();
    test_init_different_keys();

    /* Task 8: Keystream Generation Tests */
    printf("\n");
    printf("========================================\n");
    printf("TASK 8: KEYSTREAM GENERATION TESTS\n");
    printf("========================================\n");
    test_keystream_basic();
    test_keystream_null_pointers();
    test_keystream_not_initialized();
    test_keystream_large();
    test_keystream_uniqueness();
    test_keystream_different_keys();
    test_keystream_different_ivs();

    /* Integration Tests */
    printf("\n");
    printf("========================================\n");
    printf("INTEGRATION TESTS\n");
    printf("========================================\n");
    test_state_clear_and_reinit();

    /* Print summary */
    printf("\n");
    printf("========================================\n");
    printf("TEST SUMMARY\n");
    printf("========================================\n");
    printf("Tests Passed: %d\n", tests_passed);
    printf("Tests Failed: %d\n", tests_failed);
    printf("Total Tests:  %d\n", tests_passed + tests_failed);

    if (tests_failed == 0) {
        printf("\nAll tests PASSED!\n");
        return 0;
    } else {
        printf("\nSome tests FAILED!\n");
        return 1;
    }
}
