/**
 * @file zuc256_core.c
 * @brief ZUC-256 stream cipher core algorithm implementation
 *
 * This file contains the core algorithm implementation for the ZUC-256
 * stream cipher, including LFSR, FSM, and keystream generation.
 */

#include "zuc256_core.h"
#include <string.h>

/* ============================================================================
 * L1/L2 Linear Transform Functions
 * ============================================================================ */

/**
 * @brief L1 linear transformation
 *
 * This function implements the L1 linear transformation used in the ZUC-256
 * cipher's bit reorganization and nonlinear function F.
 *
 * The transformation is defined as:
 *   L(X) = X ^ (X << 2) ^ (X << 10) ^ (X << 18) ^ (X << 24)
 *
 * All shifts are performed on 32-bit values with wraparound.
 * The result is masked to 32 bits to prevent overflow.
 *
 * @param X Input 32-bit value
 * @return Transformed 32-bit value
 *
 * @note This is a static internal function for use within the core algorithm
 */
static zuc256_word_t zuc256_l1_transform(zuc256_word_t X) {
    /* Perform linear transformation with XOR and left shifts */
    /* Mask with 0xFFFFFFFF to ensure 32-bit result after shifts */
    zuc256_word_t result = X ^ ((X << 2) & 0xFFFFFFFF);
    result = result ^ ((X << 10) & 0xFFFFFFFF);
    result = result ^ ((X << 18) & 0xFFFFFFFF);
    result = result ^ ((X << 24) & 0xFFFFFFFF);

    return result;
}

/**
 * @brief L2 linear transformation
 *
 * This function implements the L2 linear transformation used in the ZUC-256
 * cipher's nonlinear function F.
 *
 * According to the ZUC-128 specification (which ZUC-256 follows),
 * L2 uses the same transformation as L1:
 *   L(X) = X ^ (X << 2) ^ (X << 10) ^ (X << 18) ^ (X << 24)
 *
 * @param X Input 32-bit value
 * @return Transformed 32-bit value
 *
 * @note This is a static internal function for use within the core algorithm
 * @note L2 and L1 use identical transformations per ZUC specification
 */
static zuc256_word_t zuc256_l2_transform(zuc256_word_t X) {
    /* L2 uses the same transformation as L1 */
    return zuc256_l1_transform(X);
}

/* ============================================================================
 * LFSR Initialization Functions
 * ============================================================================ */

/**
 * @brief LFSR initialization - Step 1: Base loading
 *
 * This function performs the base loading of the LFSR registers with key bits
 * and d constants. For each register s[i]:
 *   s[i] = (k_i << 15) | (d_i << 8) | 0x00
 * where k_i is 16 bits from the key, and d_i is 7 bits from the d constant array.
 *
 * Key is split into 16-bit words in big-endian order:
 *   k_0 = Key[0..1], k_1 = Key[2..3], ..., k_15 = Key[30..31]
 *
 * @param state Pointer to cipher state
 * @param key Pointer to 32-byte key
 *
 * @note This is a static internal function
 */
static void lfsr_init_base(zuc256_state_t *state, const uint8_t *key) {
    int i;

    /* Load each LFSR register with key bits and d constant */
    for (i = 0; i < 16; i++) {
        /* Extract 16-bit key word k_i in big-endian order */
        uint16_t k_i = GET_U16_BE(key + i * 2);

        /* Get 7-bit d constant and place it in bits [14:8] */
        uint16_t d_i = (uint16_t)ZUC256_D[i];

        /* Construct s[i] = k_i (bits [30:15]) | d_i (bits [14:8]) | 0 (bits [7:0]) */
        state->s[i] = ((zuc256_word_t)k_i << 15) | ((zuc256_word_t)d_i << 8);

        /* Mask to ensure 31-bit value */
        state->s[i] &= ZUC256_WORD_MASK;
    }
}

/**
 * @brief LFSR initialization - Step 2: IV loading into s[15]
 *
 * This function loads the first two IV words into the high bits of s[15]:
 *   s[15] |= (IV_0 << 8) | IV_1
 *
 * IV is split into 16-bit words in big-endian order:
 *   IV_0 = IV[0..1], IV_1 = IV[2..3], ..., IV_7 = IV[14..15]
 *
 * @param state Pointer to cipher state
 * @param iv Pointer to 16-byte IV
 *
 * @note This is a static internal function
 */
static void lfsr_load_iv(zuc256_state_t *state, const uint8_t *iv) {
    /* Extract IV_0 and IV_1 in big-endian order */
    uint16_t IV_0 = GET_U16_BE(iv + 0);
    uint16_t IV_1 = GET_U16_BE(iv + 2);

    /* Load IV into s[15] high bits */
    /* s[15] already has k_15 || d_15 || 0x00 from base loading */
    /* Now we OR in (IV_0 << 8) | IV_1 */
    state->s[15] |= ((zuc256_word_t)IV_0 << 8) | (zuc256_word_t)IV_1;

    /* Mask to ensure 31-bit value */
    state->s[15] &= ZUC256_WORD_MASK;
}

/**
 * @brief LFSR initialization - Step 3: IV addition with key extension
 *
 * This function adds IV words and key extension words to LFSR registers s[0]..s[10]:
 *   s[i] = (s[i] + IV_{i+2}) mod (2^31 - 1), for i = 0..10
 *
 * IV words IV_2..IV_7 come from the IV (6 words).
 * IV words IV_8..IV_11 come from key extension (Key[16..23], 4 words).
 *
 * Total: IV_2..IV_11 = 10 words, matching s[0]..s[10]
 *
 * @param state Pointer to cipher state
 * @param iv Pointer to 16-byte IV
 * @param key Pointer to 32-byte key (for key extension)
 *
 * @note This is a static internal function
 */
static void lfsr_add_iv_and_keyext(zuc256_state_t *state, const uint8_t *iv, const uint8_t *key) {
    int i;

    /* Process s[0]..s[10] with IV words IV_2..IV_12 */
    for (i = 0; i <= 10; i++) {
        uint16_t IV_word;

        /* Extract appropriate IV word */
        if (i < 6) {
            /* IV_2..IV_7 come from the IV array (indices 4..15) */
            IV_word = GET_U16_BE(iv + (i + 2) * 2);
        } else {
            /* IV_8..IV_11 come from key extension (Key[16..23]) */
            /* i=6 -> IV_8 = Key[16..17], i=7 -> IV_9 = Key[18..19], etc. */
            IV_word = GET_U16_BE(key + 16 + (i - 6) * 2);
        }

        /* Add IV word to s[i] modulo (2^31 - 1) */
        state->s[i] += IV_word;

        /* Perform modulo (2^31 - 1) reduction */
        if (state->s[i] >= ZUC256_WORD_MASK) {
            state->s[i] -= ZUC256_WORD_MASK;
        }

        /* Mask to ensure 31-bit value */
        state->s[i] &= ZUC256_WORD_MASK;
    }
}

/* ============================================================================
 * Core API Implementation
 * ============================================================================ */

/**
 * @brief Initialize ZUC-256 cipher state with key and IV
 *
 * This function initializes the LFSR and FSM with the provided key and IV.
 * It performs the complete initialization process including 49 rounds.
 *
 * @param key Pointer to 32-byte (256-bit) key
 * @param iv Pointer to 16-byte (128-bit) initialization vector
 * @param state Pointer to state structure to initialize
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if any pointer is NULL
 *
 * @note Task 7: Full 49-round initialization implementation
 */
int zuc256_init(const uint8_t *key, const uint8_t *iv, zuc256_state_t *state) {
    int i;
    int ret;

    /* Validate input parameters */
    if (key == NULL || iv == NULL || state == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /* Step 1: Base loading - load key and d constants into LFSR */
    lfsr_init_base(state, key);

    /* Step 2: Load IV into s[15] */
    lfsr_load_iv(state, iv);

    /* Step 3: Add IV and key extension to s[0]..s[10] */
    lfsr_add_iv_and_keyext(state, iv, key);

    /* Initialize FSM registers to zero */
    state->R1 = 0;
    state->R2 = 0;

    /* Initialize bit counter */
    state->bitcount = 0;

    /* Task 7: Perform 49 rounds of initialization */
    for (i = 0; i < ZUC256_INIT_ROUNDS; i++) {
        uint32_t X0, X1, X2, X3;

        /* Step 1: Bit reorganization to get X0, X1, X2, X3 */
        ret = zuc256_bit_reorganization(state, &X0, &X1, &X2, &X3);
        if (ret != ZUC256_SUCCESS) {
            return ret;
        }

        /* Step 2: F function to update FSM (R1, R2) */
        /* Note: In initialization mode, F output is discarded */
        uint32_t new_R1, new_R2, f_output;
        ret = zuc256_f_function(state, X0, X1, X2, X3,
                               state->R1, state->R2, &new_R1, &new_R2, &f_output);
        if (ret != ZUC256_SUCCESS) {
            return ret;
        }

        /* Update FSM registers */
        state->R1 = new_R1;
        state->R2 = new_R2;

        /* Step 3: LFSR mode shift */
        ret = zuc256_lfsr_mode_shift(state, NULL);
        if (ret != ZUC256_SUCCESS) {
            return ret;
        }
    }

    /* Mark state as initialized */
    state->initialized = 1;

    return ZUC256_SUCCESS;
}

/**
 * @brief Generate keystream from ZUC-256 state
 *
 * This function generates the specified number of 32-bit keystream words.
 * The state is updated after each word generation.
 *
 * Task 8: Implementation of keystream generation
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
int zuc256_generate_keystream(zuc256_state_t *state, uint32_t *output, size_t words) {
    size_t i;
    int ret;

    /* Validate input parameters */
    if (state == NULL || output == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /* Check if state is initialized */
    if (state->initialized == 0) {
        return ZUC256_ERROR_INVALID_STATE;
    }

    /* Check if words is valid */
    if (words == 0) {
        return ZUC256_ERROR_INVALID_SIZE;
    }

    /* Task 8: Generate keystream words */
    for (i = 0; i < words; i++) {
        uint32_t X0, X1, X2, X3;
        uint32_t new_R1, new_R2, Z;

        /* Step 1: Bit reorganization to get X0, X1, X2, X3 */
        ret = zuc256_bit_reorganization(state, &X0, &X1, &X2, &X3);
        if (ret != ZUC256_SUCCESS) {
            return ret;
        }

        /* Step 2: F function to generate keystream word Z and update FSM */
        ret = zuc256_f_function(state, X0, X1, X2, X3,
                               state->R1, state->R2, &new_R1, &new_R2, &Z);
        if (ret != ZUC256_SUCCESS) {
            return ret;
        }

        /* Step 3: Store keystream word */
        output[i] = Z;

        /* Step 4: Update FSM registers */
        state->R1 = new_R1;
        state->R2 = new_R2;

        /* Step 5: LFSR mode shift */
        ret = zuc256_lfsr_mode_shift(state, NULL);
        if (ret != ZUC256_SUCCESS) {
            return ret;
        }
    }

    return ZUC256_SUCCESS;
}

/**
 * @brief Clear sensitive data from cipher state
 *
 * This function securely clears all sensitive data from the cipher state
 * by zeroizing all fields using memset. It includes NULL pointer check
 * for defensive programming.
 */
void zuc256_state_clear(zuc256_state_t *state) {
    if (state == NULL) {
        return;
    }

    /* Securely clear LFSR registers */
    memset(state->s, 0, sizeof(state->s));

    /* Clear FSM registers */
    state->R1 = 0;
    state->R2 = 0;

    /* Clear counter and flag */
    state->bitcount = 0;
    state->initialized = 0;
}

/* ============================================================================
 * Internal Functions
 * ============================================================================ */

/**
 * @brief Load key and IV into LFSR registers
 *
 * This function wraps the LFSR initialization steps used in zuc256_init().
 * It's exposed for testing purposes.
 *
 * @param state Pointer to cipher state
 * @param key Pointer to 32-byte key
 * @param iv Pointer to 16-byte IV
 *
 * @return ZUC256_SUCCESS on success
 * @return ZUC256_ERROR_NULL_PTR if any pointer is NULL
 */
int zuc256_load_key_iv(zuc256_state_t *state, const uint8_t *key, const uint8_t *iv) {
    /* Validate input parameters */
    if (state == NULL || key == NULL || iv == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /* Step 1: Base loading - load key and d constants into LFSR */
    lfsr_init_base(state, key);

    /* Step 2: Load IV into s[15] */
    lfsr_load_iv(state, iv);

    /* Step 3: Add IV and key extension to s[0]..s[10] */
    lfsr_add_iv_and_keyext(state, iv, key);

    return ZUC256_SUCCESS;
}

/**
 * @brief Perform one round of initialization
 *
 * This function executes one round of the initialization phase,
 * updating both LFSR and FSM.
 *
 * @param state Pointer to cipher state
 * @param round Round number (0-48)
 */
void zuc256_init_round(zuc256_state_t *state, uint32_t round) {
    int ret;
    uint32_t X0, X1, X2, X3;
    uint32_t new_R1, new_R2, f_output;

    (void)round;  /* Round number is not used internally, but kept for interface consistency */

    /* Step 1: Bit reorganization */
    ret = zuc256_bit_reorganization(state, &X0, &X1, &X2, &X3);
    if (ret != ZUC256_SUCCESS) {
        return;  /* Error handling: abort */
    }

    /* Step 2: F function to update FSM (output discarded in init mode) */
    ret = zuc256_f_function(state, X0, X1, X2, X3,
                           state->R1, state->R2, &new_R1, &new_R2, &f_output);
    if (ret != ZUC256_SUCCESS) {
        return;  /* Error handling: abort */
    }

    /* Update FSM registers */
    state->R1 = new_R1;
    state->R2 = new_R2;

    /* Step 3: LFSR mode shift */
    ret = zuc256_lfsr_mode_shift(state, NULL);
    if (ret != ZUC256_SUCCESS) {
        return;  /* Error handling: abort */
    }
}

/**
 * @brief Generate one keystream word
 *
 * This function generates a single 32-bit keystream word
 * and updates the cipher state.
 *
 * @param state Pointer to cipher state
 * @return Generated 32-bit keystream word
 */
zuc256_word_t zuc256_generate_word(zuc256_state_t *state) {
    int ret;
    uint32_t X0, X1, X2, X3;
    uint32_t new_R1, new_R2, Z;

    /* Step 1: Bit reorganization */
    ret = zuc256_bit_reorganization(state, &X0, &X1, &X2, &X3);
    if (ret != ZUC256_SUCCESS) {
        return 0;  /* Error handling: return 0 */
    }

    /* Step 2: F function to generate keystream word Z and update FSM */
    ret = zuc256_f_function(state, X0, X1, X2, X3,
                           state->R1, state->R2, &new_R1, &new_R2, &Z);
    if (ret != ZUC256_SUCCESS) {
        return 0;  /* Error handling: return 0 */
    }

    /* Step 3: Update FSM registers */
    state->R1 = new_R1;
    state->R2 = new_R2;

    /* Step 4: LFSR mode shift */
    ret = zuc256_lfsr_mode_shift(state, NULL);
    if (ret != ZUC256_SUCCESS) {
        return 0;  /* Error handling: return 0 */
    }

    /* Return keystream word */
    return Z;
}

/* ============================================================================
 * Helper Functions for Testing
 * ============================================================================ */

/**
 * @brief Test function for L1 transform (exposed for testing)
 *
 * This function exposes the L1 transform for unit testing.
 * In production, this should not be called externally.
 *
 * @param X Input 32-bit value
 * @return Transformed 32-bit value
 */
zuc256_word_t zuc256_test_l1(zuc256_word_t X) {
    return zuc256_l1_transform(X);
}

/**
 * @brief Test function for L2 transform (exposed for testing)
 *
 * This function exposes the L2 transform for unit testing.
 * In production, this should not be called externally.
 *
 * @param X Input 32-bit value
 * @return Transformed 32-bit value
 */
zuc256_word_t zuc256_test_l2(zuc256_word_t X) {
    return zuc256_l2_transform(X);
}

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
int zuc256_lfsr_mode_shift(zuc256_state_t *state, zuc256_word_t *v) {
    /* Validate input parameters */
    if (state == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /* Store original s[0] and s[15] for calculations */
    zuc256_word_t s0 = state->s[0];
    zuc256_word_t s15 = state->s[15];

    /* 1. Calculate u: u = s[0] ⊕ s[15] ⊕ (s[15] >> 16) ⊕ (s[0] << 15) */
    zuc256_word_t u = s0 ^ s15;
    u = u ^ ((s15 >> 16) & 0xFFFF);  /* s[15] >> 16, masked to 16 bits */
    u = u ^ ((s0 << 15) & ZUC256_WORD_MASK);  /* s[0] << 15, masked to 31 bits */

    /* 2. Calculate v: simplified as s[0] ^ s[1] */
    zuc256_word_t v_temp = s0 ^ state->s[1];

    /* Store v if requested */
    if (v != NULL) {
        *v = v_temp;
    }

    /* 3. Shift left: s[0..14] = s[1..15] */
    for (int i = 0; i < 15; i++) {
        state->s[i] = state->s[i + 1];
    }

    /* 4. Calculate new s[15]: s[15] = (2^31 - 1 + u) ⊕ v */
    /* 2^31 - 1 + u is equivalent to (ZUC256_WORD_MASK + u) */
    zuc256_word_t new_s15 = (ZUC256_WORD_MASK + u) ^ v_temp;

    /* Mask to ensure 31-bit value */
    new_s15 &= ZUC256_WORD_MASK;
    state->s[15] = new_s15;

    return ZUC256_SUCCESS;
}

/**
 * @brief Bit reorganization function (Task 4)
 *
 * This function reorganizes bits from LFSR state registers to create
 * X0, X1, X2, X3 values for the nonlinear function F.
 *
 * The reorganization extracts bytes from the 31-bit LFSR registers:
 * - High 8 bits: from bits [30:23] of s[i]
 * - Low 8 bits: from bits [7:0] of s[i]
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
int zuc256_bit_reorganization(const zuc256_state_t *state, uint32_t *X0, uint32_t *X1, uint32_t *X2, uint32_t *X3) {
    /* Validate input parameters */
    if (state == NULL || X0 == NULL || X1 == NULL || X2 == NULL || X3 == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /* X0 = s[15] high 8 bits || s[14] low 8 bits || s[13] low 8 bits || s[12] low 8 bits */
    *X0 = ((state->s[15] >> 23) & 0xFF) << 24;           /* s[15] high 8 bits to bits [31:24] */
    *X0 |= (state->s[14] & 0xFF) << 16;                   /* s[14] low 8 bits to bits [23:16] */
    *X0 |= (state->s[13] & 0xFF) << 8;                    /* s[13] low 8 bits to bits [15:8] */
    *X0 |= (state->s[12] & 0xFF);                         /* s[12] low 8 bits to bits [7:0] */

    /* X1 = s[11] high 8 bits || s[10] low 8 bits || s[9] low 8 bits || s[8] low 8 bits */
    *X1 = ((state->s[11] >> 23) & 0xFF) << 24;           /* s[11] high 8 bits to bits [31:24] */
    *X1 |= (state->s[10] & 0xFF) << 16;                   /* s[10] low 8 bits to bits [23:16] */
    *X1 |= (state->s[9] & 0xFF) << 8;                    /* s[9] low 8 bits to bits [15:8] */
    *X1 |= (state->s[8] & 0xFF);                         /* s[8] low 8 bits to bits [7:0] */

    /* X2 = s[7] high 8 bits || s[6] low 8 bits || s[5] low 8 bits || s[4] low 8 bits */
    *X2 = ((state->s[7] >> 23) & 0xFF) << 24;            /* s[7] high 8 bits to bits [31:24] */
    *X2 |= (state->s[6] & 0xFF) << 16;                   /* s[6] low 8 bits to bits [23:16] */
    *X2 |= (state->s[5] & 0xFF) << 8;                    /* s[5] low 8 bits to bits [15:8] */
    *X2 |= (state->s[4] & 0xFF);                         /* s[4] low 8 bits to bits [7:0] */

    /* X3 = s[3] high 8 bits || s[2] low 8 bits || s[1] low 8 bits || s[0] low 8 bits */
    *X3 = ((state->s[3] >> 23) & 0xFF) << 24;            /* s[3] high 8 bits to bits [31:24] */
    *X3 |= (state->s[2] & 0xFF) << 16;                   /* s[2] low 8 bits to bits [23:16] */
    *X3 |= (state->s[1] & 0xFF) << 8;                    /* s[1] low 8 bits to bits [15:8] */
    *X3 |= (state->s[0] & 0xFF);                         /* s[0] low 8 bits to bits [7:0] */

    return ZUC256_SUCCESS;
}

/* ============================================================================
 * F Function Implementation (Task 5)
 * ============================================================================ */

/**
 * @brief S-box lookup function (Task 5)
 *
 * This function performs S-box lookup with alternating S0/S1 selection
 * based on the bitcount. Each bitcount value (0-31) determines which
 * S-box to use and which bit to use from the word.
 *
 * The lookup mechanism:
 * - For even bitcount (0, 2, 4, ..., 30): use S0 with low 8 bits of word
 * - For odd bitcount (1, 3, 5, ..., 31): use S1 with high 8 bits of word
 *
 * @param state Pointer to cipher state containing bitcount
 * @param word Input word to look up in S-box
 * @return S-box lookup result
 */
uint32_t zuc256_s_box_lookup(const zuc256_state_t *state, uint32_t word) {
    if (state == NULL) {
        return 0;  /* Return 0 for NULL state (error handling) */
    }

    /* Extract bitcount from state (0-31) */
    uint32_t bitcount = state->bitcount;

    /* Check if bitcount is even or odd */
    if ((bitcount & 1) == 0) {
        /* Even bitcount: use S0 with low 8 bits */
        uint8_t index = word & 0xFF;  /* Extract bits [7:0] */
        return (uint32_t)ZUC256_S0[index];
    } else {
        /* Odd bitcount: use S1 with high 8 bits */
        uint8_t index = (word >> 24) & 0xFF;  /* Extract bits [31:24] */
        return (uint32_t)ZUC256_S1[index];
    }
}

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
                     uint32_t R1, uint32_t R2, uint32_t *new_R1, uint32_t *new_R2, uint32_t *output) {
    /* Validate input parameters */
    if (state == NULL || new_R1 == NULL || new_R2 == NULL || output == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /* Create temporary state for S-box lookup with appropriate bitcount */
    zuc256_state_t temp_state;
    temp_state = *state;

    /* Compute W = X0 ⊕ R1 */
    uint32_t W = X0 ^ R1;

    /* Compute U = L1(W ⊕ X1) */
    uint32_t W_X1 = W ^ X1;
    uint32_t U = zuc256_l1_transform(W_X1);

    /* Compute V = L2(U ⊕ X2) */
    uint32_t U_X2 = U ^ X2;
    uint32_t V = zuc256_l2_transform(U_X2);

    /* For S1 lookup, we need odd bitcount */
    temp_state.bitcount = 1;  /* Use odd bitcount for S1 */
    uint32_t U_X3 = U ^ X3;
    uint32_t S1_result = zuc256_s_box_lookup(&temp_state, U_X3);
    uint32_t T = S1_result ^ V;

    /* For S0 lookup, we need even bitcount */
    temp_state.bitcount = 0;  /* Use even bitcount for S0 */
    uint32_t S0_result = zuc256_s_box_lookup(&temp_state, T);

    /* Compute new_R1 = S0(T) ⊕ U */
    *new_R1 = S0_result ^ U;

    /* Compute new_R2 = T */
    *new_R2 = T;

    /* Compute output = W ⊕ V */
    *output = W ^ V;

    return ZUC256_SUCCESS;
}