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

/**
 * @brief Bit reorganization function (Task 4)
 *
 * This function reorganizes bits from LFSR state registers to create
 * X0, X1, X2, X3 values for the nonlinear function F.
 *
 * The reorganization is:
 * - X0 = s[15] high 8 bits || s[14] low 8 bits || s[13] low 8 bits || s[12] low 8 bits
 * - X1 = s[11] high 8 bits || s[10] low 8 bits || s[9] low 8 bits || s[8] low 8 bits
 * - X2 = s[7] high 8 bits || s[6] low 8 bits || s[5] low 8 bits || s[4] low 8 bits
 * - X3 = s[3] high 8 bits || s[2] low 8 bits || s[1] low 8 bits || s[0] low 8 bits
 *
 * @param state Pointer to cipher state containing LFSR registers
 * @param X0 Pointer to store X0 value (output)
 * @param X1 Pointer to store X1 value (output)
 * @param X2 Pointer to store X2 value (output)
 * @param X3 Pointer to store X3 value (output)
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if state or any X pointer is NULL
 */
int zuc256_bit_reorganization(const zuc256_state_t *state, uint32_t *X0, uint32_t *X1, uint32_t *X2, uint32_t *X3);

/**
 * @brief LFSR working mode shift function (Task 6)
 *
 * This function performs one step of the LFSR working mode shift operation.
 * It updates the LFSR state according to the ZUC-256 specification:
 *
 * 1. u = s[0] ⊕ s[15] ⊕ (s[15] >> 16) ⊕ (s[0] << 15)
 * 2. v = bit_reorganization output (currently simplified as s[0] ^ s[1])
 * 3. s[0..14] = s[1..15] (shift left)
 * 4. s[15] = (2^31 - 1 + u) ⊕ v
 *
 * @param state Pointer to cipher state containing LFSR registers
 * @param v Pointer to store v value (output), can be NULL if not needed
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if state is NULL
 */
int zuc256_lfsr_mode_shift(zuc256_state_t *state, zuc256_word_t *v);

/**
 * @brief S-box lookup function (Task 5)
 *
 * This function performs S-box lookup with alternating S0/S1 selection
 * based on the bitcount. Each bitcount value (0-31) determines which
 * S-box to use and which bit to use from the word.
 *
 * @param state Pointer to cipher state containing bitcount
 * @param word Input word to look up in S-box
 * @return S-box lookup result
 */
uint32_t zuc256_s_box_lookup(const zuc256_state_t *state, uint32_t word);

/**
 * @brief F function (nonlinear function) - Task 5
 *
 * This function implements the nonlinear function F used in ZUC-256.
 * The function computes:
 *   W = X0 ⊕ R1
 *   U = L1(W ⊕ X1)
 *   V = L2(U ⊕ X2)
 *   T = S1(U ⊕ X3) ⊕ V
 *   new_R1 = S0(T) ⊕ U
 *   new_R2 = T
 *   output = W ⊕ V
 *
 * @param state Pointer to cipher state (used for S-box lookup)
 * @param X0 Input word 0
 * @param X1 Input word 1
 * @param X2 Input word 2
 * @param X3 Input word 3
 * @param R1 Current R1 value (input)
 * @param R2 Current R2 value (input)
 * @param new_R1 Pointer to store new R1 value (output)
 * @param new_R2 Pointer to store new R2 value (output)
 * @param output Pointer to store function output (output)
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if any pointer is NULL
 */
int zuc256_f_function(const zuc256_state_t *state, uint32_t X0, uint32_t X1, uint32_t X2, uint32_t X3,
                     uint32_t R1, uint32_t R2, uint32_t *new_R1, uint32_t *new_R2, uint32_t *output);

#endif /* ZUC256_CORE_H */
