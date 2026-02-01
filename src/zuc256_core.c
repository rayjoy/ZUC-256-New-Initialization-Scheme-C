/**
 * @file zuc256_core.c
 * @brief ZUC-256 stream cipher core algorithm implementation
 *
 * Implemented according to "A New Initialization Scheme of the ZUC-256 Stream Cipher".
 */

#include "zuc256_core.h"
#include <string.h>

/* ============================================================================
 * Helper Macros
 * ============================================================================ */

/* Rotate Left 32-bit */
#define ROTL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

/* Modular arithmetic in GF(2^31 - 1) */
static zuc256_word_t add_mod31(uint32_t a, uint32_t b) {
    uint32_t v = a + b;
    v = (v & ZUC256_WORD_MASK) + (v >> 31);
    if (v >= ZUC256_WORD_MASK) {
        v -= ZUC256_WORD_MASK;
    }
    if (v == 0) {
        v = ZUC256_WORD_MASK;
    }
    return v;
}

/**
 * @brief Multiply by power of 2 modulo 2^31 - 1
 */
static zuc256_word_t mul_pow2_mod31(zuc256_word_t a, int k) {
    return ((a << k) | (a >> (31 - k))) & ZUC256_WORD_MASK;
}


/* ============================================================================
 * L1/L2 Linear Transform Functions
 * ============================================================================ */

static uint32_t zuc_l1(uint32_t X) {
    return X ^ ROTL(X, 2) ^ ROTL(X, 10) ^ ROTL(X, 18) ^ ROTL(X, 24);
}

static uint32_t zuc_l2(uint32_t X) {
    return X ^ ROTL(X, 8) ^ ROTL(X, 14) ^ ROTL(X, 22) ^ ROTL(X, 30);
}


/* ============================================================================
 * S-Box Function S(W)
 * ============================================================================ */

static uint32_t zuc_S(uint32_t W) {
    uint8_t w0 = (W >> 24) & 0xFF;
    uint8_t w1 = (W >> 16) & 0xFF;
    uint8_t w2 = (W >> 8) & 0xFF;
    uint8_t w3 = W & 0xFF;

    uint32_t res = 0;
    res |= ((uint32_t)ZUC256_S0[w0]) << 24;
    res |= ((uint32_t)ZUC256_S1[w1]) << 16;
    res |= ((uint32_t)ZUC256_S0[w2]) << 8;
    res |= ((uint32_t)ZUC256_S1[w3]);
    
    return res;
}


/* ============================================================================
 * LFSR Initialization Functions
 * ============================================================================ */

/**
 * @brief Load Key and IV into LFSR (New Scheme)
 * Accepts custom D constants for MAC generation.
 */
static void lfsr_init_load(zuc256_state_t *state, const uint8_t *key, const uint8_t *iv, const uint8_t *d_ops) {
    for (int i = 0; i < 16; i++) {
        uint8_t part1 = key[i];       /* Ki */
        uint8_t part2 = d_ops[i] & 0x7F;  /* di (7 bits) using provided constants */
        uint8_t part3, part4;

        if (i >= 0 && i <= 6) {
            part3 = key[16 + i];
            part4 = key[24 + i];
        } else if (i >= 7 && i <= 14) {
            part3 = iv[i - 7];
            part4 = iv[i - 7 + 8];
        } else { /* i == 15 */
            part3 = key[23];
            part4 = key[31];
        }
        
        zuc256_word_t s = 0;
        s |= ((zuc256_word_t)part1) << 23; /* 8 bits (30..23) */
        s |= ((zuc256_word_t)part2) << 16; /* 7 bits (22..16) */
        s |= ((zuc256_word_t)part3) << 8;  /* 8 bits (15..8) */
        s |=  (zuc256_word_t)part4;        /* 8 bits (7..0) */

        state->s[i] = s;
    }
}

/* ============================================================================
 * Core Algorithm Blocks
 * ============================================================================ */

static void bit_reorganization_internal(const zuc256_state_t *state, uint32_t *X0, uint32_t *X1, uint32_t *X2, uint32_t *X3) {
    #define S_H(s) ((uint16_t)((s) >> 15))
    #define S_L(s) ((uint16_t)((s) & 0xFFFF))

    *X0 = ((uint32_t)S_H(state->s[15]) << 16) | (uint32_t)S_L(state->s[14]);
    *X1 = ((uint32_t)S_L(state->s[11]) << 16) | (uint32_t)S_H(state->s[9]);
    *X2 = ((uint32_t)S_L(state->s[7])  << 16) | (uint32_t)S_H(state->s[5]);
    *X3 = ((uint32_t)S_L(state->s[2])  << 16) | (uint32_t)S_H(state->s[0]);
    
    #undef S_H
    #undef S_L
}

static uint32_t f_function_internal(zuc256_state_t *state, uint32_t X0, uint32_t X1, uint32_t X2) {
    /* W = (X0 ^ R1) + R2 */
    uint32_t W = (X0 ^ state->R1) + state->R2;
    /* W1 = R1 + X1 */
    uint32_t W1 = state->R1 + X1;
    /* W2 = R2 ^ X2 */
    uint32_t W2 = state->R2 ^ X2;

    /* Combine for L1/L2 */
    uint16_t W1L = (uint16_t)(W1 & 0xFFFF);
    uint16_t W1H = (uint16_t)(W1 >> 16);
    uint16_t W2L = (uint16_t)(W2 & 0xFFFF);
    uint16_t W2H = (uint16_t)(W2 >> 16);

    uint32_t u_in = ((uint32_t)W1L << 16) | W2H;
    uint32_t v_in = ((uint32_t)W2L << 16) | W1H;

    uint32_t U = zuc_l1(u_in);
    uint32_t V = zuc_l2(v_in);
    
    state->R1 = zuc_S(U);
    state->R2 = zuc_S(V);

    return W;
}

static void lfsr_update(zuc256_state_t *state, uint32_t u, int init_mode) {
    zuc256_word_t v = 0;
    
    /* v = 2^15*s15 + 2^17*s13 + 2^21*s10 + 2^20*s4 + (1+2^8)*s0 */
    zuc256_word_t t1 = mul_pow2_mod31(state->s[15], 15);
    zuc256_word_t t2 = mul_pow2_mod31(state->s[13], 17);
    zuc256_word_t t3 = mul_pow2_mod31(state->s[10], 21);
    zuc256_word_t t4 = mul_pow2_mod31(state->s[4], 20);
    zuc256_word_t t5 = add_mod31(state->s[0], mul_pow2_mod31(state->s[0], 8));

    v = add_mod31(t1, t2);
    v = add_mod31(v, t3);
    v = add_mod31(v, t4);
    v = add_mod31(v, t5);

    if (v == 0) v = ZUC256_WORD_MASK;

    zuc256_word_t s16;
    if (init_mode) {
        /* u is W >> 1. W is 32-bit. */
        u = u & ZUC256_WORD_MASK;
        s16 = add_mod31(v, u);
    } else {
        s16 = v;
    }
    
    if (s16 == 0) s16 = ZUC256_WORD_MASK;

    /* Shift registers */
    for (int i = 0; i < 15; i++) {
        state->s[i] = state->s[i+1];
    }
    state->s[15] = s16;
}

/* ============================================================================
 * Public API
 * ============================================================================ */

/* Internal initialization that accepts D constants */
int zuc256_init_with_d(const uint8_t *key, const uint8_t *iv, const uint8_t *d_ops, zuc256_state_t *state) {
    if (key == NULL || iv == NULL || d_ops == NULL || state == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    lfsr_init_load(state, key, iv, d_ops);

    state->R1 = 0;
    state->R2 = 0;
    state->initialized = 0;

    /* 48 Rounds Initialization */
    for (int i = 0; i < 48; i++) {
        uint32_t X0, X1, X2, X3, W;
        bit_reorganization_internal(state, &X0, &X1, &X2, &X3);
        W = f_function_internal(state, X0, X1, X2);
        lfsr_update(state, W >> 1, 1 /* Init Mode */);
    }

    /* Last round (Round 49?) */
    {
        uint32_t X0, X1, X2, X3;
        bit_reorganization_internal(state, &X0, &X1, &X2, &X3);
        f_function_internal(state, X0, X1, X2); /* Output W discarded */
        lfsr_update(state, 0, 0 /* Work Mode */);
    }

    state->initialized = 1;
    return ZUC256_SUCCESS;
}

int zuc256_init(const uint8_t *key, const uint8_t *iv, zuc256_state_t *state) {
    /* Use default ZUC256_D constants */
    return zuc256_init_with_d(key, iv, ZUC256_D, state);
}

int zuc256_generate_keystream(zuc256_state_t *state, uint32_t *output, size_t words) {
    if (state == NULL || output == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (!state->initialized) {
        return ZUC256_ERROR_INVALID_STATE;
    }

    for (size_t i = 0; i < words; i++) {
        uint32_t X0, X1, X2, X3, W, Z;
        
        bit_reorganization_internal(state, &X0, &X1, &X2, &X3);
        W = f_function_internal(state, X0, X1, X2);
        Z = W ^ X3;
        output[i] = Z;
        
        lfsr_update(state, 0, 0 /* Work Mode */);
    }

    return ZUC256_SUCCESS;
}

void zuc256_state_clear(zuc256_state_t *state) {
    if (state) {
        memset(state, 0, sizeof(zuc256_state_t));
    }
}

/* ============================================================================
 * Internal Testing Helpers
 * ============================================================================ */

zuc256_word_t zuc256_test_l1(zuc256_word_t X) {
    return zuc_l1(X);
}

zuc256_word_t zuc256_test_l2(zuc256_word_t X) {
    return zuc_l2(X);
}

int zuc256_load_key_iv(zuc256_state_t *state, const uint8_t *key, const uint8_t *iv) {
    if(!state || !key || !iv) return ZUC256_ERROR_NULL_PTR;
    lfsr_init_load(state, key, iv, ZUC256_D); /* Use default D for compat test */
    return ZUC256_SUCCESS;
}

int zuc256_bit_reorganization(const zuc256_state_t *state, uint32_t *X0, uint32_t *X1, uint32_t *X2, uint32_t *X3) {
    if(!state || !X0 || !X1 || !X2 || !X3) return ZUC256_ERROR_NULL_PTR;
    bit_reorganization_internal(state, X0, X1, X2, X3);
    return ZUC256_SUCCESS;
}
