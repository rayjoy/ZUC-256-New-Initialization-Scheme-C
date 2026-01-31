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
 * including the LFSR registers and FSM registers.
 */
typedef struct {
    /** LFSR state registers s[0] to s[15] (31-bit each) */
    zuc256_word_t s[ZUC256_LFSR_SIZE];

    /** FSM register R1 (31-bit) */
    zuc256_word_t R1;

    /** FSM register R2 (31-bit) */
    zuc256_word_t R2;

    /** Bit counter for initialization (0-31) */
    uint32_t bitcount;

    /** Initialization flag: 0 = not initialized, 1 = initialized */
    int initialized;
} zuc256_state_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Initialize ZUC-256 cipher state with key and IV
 *
 * This function initializes the LFSR and FSM with the provided key and IV.
 * It performs the full initialization process (49 rounds).
 *
 * @param key Pointer to 32-byte (256-bit) key
 * @param iv Pointer to 16-byte (128-bit) initialization vector
 * @param state Pointer to state structure to initialize
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if any pointer is NULL
 * @return ZUC256_ERROR_INVALID_KEY_SIZE if key size is invalid
 * @return ZUC256_ERROR_INVALID_IV_SIZE if IV size is invalid
 */
int zuc256_init(const uint8_t *key, const uint8_t *iv, zuc256_state_t *state);

/**
 * @brief Generate keystream from ZUC-256 state
 *
 * This function generates the specified number of 32-bit keystream words.
 * The state is updated after each word generation.
 *
 * @param state Pointer to initialized cipher state
 * @param output Buffer to store generated keystream words (must have space for 'words' entries)
 * @param words Number of 32-bit words to generate
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if state or output is NULL
 * @return ZUC256_ERROR_INVALID_STATE if state is not initialized
 * @return ZUC256_ERROR_INVALID_SIZE if words is zero
 */
int zuc256_generate_keystream(zuc256_state_t *state, uint32_t *output, size_t words);

/**
 * @brief Clear sensitive data from cipher state
 *
 * This function securely clears all sensitive data from the cipher state
 * by zeroizing all fields. Should be called after the cipher is no longer
 * needed to prevent sensitive data leakage.
 *
 * @param state Pointer to state structure to clear
 */
void zuc256_state_clear(zuc256_state_t *state);

/* ============================================================================
 * Internal Functions (for testing)
 * ============================================================================ */

/**
 * @brief Load key and IV into LFSR registers
 *
 * This internal function loads the 256-bit key and 128-bit IV into
 * the LFSR registers according to the ZUC-256 specification.
 *
 * @param state Pointer to cipher state
 * @param key Pointer to 32-byte key
 * @param iv Pointer to 16-byte IV
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if any pointer is NULL
 */
int zuc256_load_key_iv(zuc256_state_t *state, const uint8_t *key, const uint8_t *iv);

/**
 * @brief Perform one round of initialization
 *
 * This internal function executes one round of the initialization phase,
 * updating both LFSR and FSM.
 *
 * @param state Pointer to cipher state
 * @param round Round number (0-48)
 */
void zuc256_init_round(zuc256_state_t *state, uint32_t round);

/**
 * @brief Generate one keystream word
 *
 * This internal function generates a single 32-bit keystream word
 * and updates the cipher state.
 *
 * @param state Pointer to cipher state
 * @return Generated 32-bit keystream word
 */
zuc256_word_t zuc256_generate_word(zuc256_state_t *state);

/* ============================================================================
 * Test Helper Functions
 * ============================================================================ */

/**
 * @brief Test function for L1 transform
 *
 * Exposed for unit testing only. Do not use in production.
 *
 * @param X Input 32-bit value
 * @return Transformed 32-bit value
 */
zuc256_word_t zuc256_test_l1(zuc256_word_t X);

/**
 * @brief Test function for L2 transform
 *
 * Exposed for unit testing only. Do not use in production.
 *
 * @param X Input 32-bit value
 * @return Transformed 32-bit value
 */
zuc256_word_t zuc256_test_l2(zuc256_word_t X);

#endif /* ZUC256_CORE_H */
