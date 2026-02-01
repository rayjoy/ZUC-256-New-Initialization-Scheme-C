/**
 * @file zuc256_core.h
 * @brief ZUC-256 stream cipher core algorithm interface
 *
 * This file contains the core algorithm state structure and function
 * declarations for the ZUC-256 stream cipher implementation.
 */

#ifndef ZUC256_CORE_H
#define ZUC256_CORE_H

#include "zuc256_common.h"

/* ============================================================================
 * State Structure
 * ============================================================================ */

/**
 * @brief ZUC-256 cipher state
 *
 * This structure holds the complete state of the ZUC-256 cipher,
 * including the 16 LFSR registers and 2 FSM registers.
 */
typedef struct {
    /** LFSR state registers s[0] to s[15] (31-bit each) */
    zuc256_word_t s[ZUC256_LFSR_SIZE];

    /** FSM register R1 (32-bit) */
    zuc256_word_t R1;

    /** FSM register R2 (32-bit) */
    zuc256_word_t R2;

    /** Initialization flag: 0 = not initialized, 1 = initialized */
    int initialized;
} zuc256_state_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Initialize ZUC-256 cipher state with key and IV
 * @param key Pointer to 32-byte (256-bit) key
 * @param iv Pointer to 16-byte (128-bit) initialization vector
 * @param state Pointer to state structure to initialize
 * @return ZUC256_SUCCESS on success, error code otherwise
 */
int zuc256_init(const uint8_t *key, const uint8_t *iv, zuc256_state_t *state);

/**
 * @brief Initialize ZUC-256 cipher state with key, IV, and custom D constants
 *        Used for MAC generation which requires different D constants.
 * @param key Pointer to 32-byte (256-bit) key
 * @param iv Pointer to 16-byte (128-bit) initialization vector
 * @param d_ops Pointer to 16-byte array of D constants
 * @param state Pointer to state structure to initialize
 * @return ZUC256_SUCCESS on success, error code otherwise
 */
int zuc256_init_with_d(const uint8_t *key, const uint8_t *iv, const uint8_t *d_ops, zuc256_state_t *state);

/**
 * @brief Generate keystream from ZUC-256 state
 * @param state Pointer to initialized cipher state
 * @param output Buffer to store generated keystream words
 * @param words Number of 32-bit words to generate
 * @return ZUC256_SUCCESS on success, error code otherwise
 */
int zuc256_generate_keystream(zuc256_state_t *state, uint32_t *output, size_t words);

/**
 * @brief Clear sensitive data from cipher state
 * @param state Pointer to state structure to clear
 */
void zuc256_state_clear(zuc256_state_t *state);

/* ============================================================================
 * Test Helper Functions (Exposed for compatibility/testing)
 * ============================================================================ */

zuc256_word_t zuc256_test_l1(zuc256_word_t X);
zuc256_word_t zuc256_test_l2(zuc256_word_t X);
int zuc256_load_key_iv(zuc256_state_t *state, const uint8_t *key, const uint8_t *iv);
int zuc256_bit_reorganization(const zuc256_state_t *state, uint32_t *X0, uint32_t *X1, uint32_t *X2, uint32_t *X3);

#endif /* ZUC256_CORE_H */
