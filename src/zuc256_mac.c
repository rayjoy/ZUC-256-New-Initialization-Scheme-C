/**
 * @file zuc256_mac.c
 * @brief ZUC-256 Message Authentication Code Implementation
 *
 * Implements the MAC generation as specified in "A New Initialization Scheme of the ZUC-256 Stream Cipher".
 * Algorithm:
 * 1. Initialize ZUC-256 with specific D constants based on Tag Size (32/64/128).
 * 2. Generate Keystream Z.
 * 3. Tag = Z[0...t-1]
 * 4. For each message bit m_i:
 *      If m_i == 1: Tag ^= Z[t+i ... 2t+i-1] (Window W_i)
 * 5. Final Step: Tag ^= Z[L+t ... L+2t-1] (Window W_L)
 *
 * @date 2026-01-31
 */

#include "zuc256_mac.h"
#include "zuc256_core.h"
#include <string.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

/* Base D constants (Same as standard except where modified) */
/* Standard: d0=64, d1=43, d2=7B ... */

/* MAC Constants for T=32 */
static const uint8_t D_MAC_32[16] = {
    0x64, 0x43, 0x7A, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};
/* Changes from Std: d2=0x7A (was 0x7B) */

/* MAC Constants for T=64 */
static const uint8_t D_MAC_64[16] = {
    0x65, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};
/* Changes from Std: d0=0x65 (was 0x64) */

/* MAC Constants for T=128 */
static const uint8_t D_MAC_128[16] = {
    0x65, 0x43, 0x7A, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};
/* Changes from Std: d0=0x65, d2=0x7A */


/* ============================================================================
 * Helper Functions
 * ============================================================================ */

/**
 * @brief Get the next bit from the ZUC keystream
 * 
 * Generates keystream words on demand.
 * Bit 0 of keystream is MSB of first word.
 */
static uint8_t get_next_keystream_bit(zuc256_mac_state_t *state) {
    if (state->k_bit_index >= 32) {
        /* Generate next word */
        zuc256_generate_keystream(&state->zuc_state, &state->current_k_word, 1);
        state->k_bit_index = 0;
    }

    /* Extract bit at current index (MSB first) */
    /* Index 0 -> Bit 31, Index 31 -> Bit 0 */
    uint8_t bit = (state->current_k_word >> (31 - state->k_bit_index)) & 1;
    state->k_bit_index++;
    return bit;
}

/**
 * @brief Left shift the window by 1 bit and insert new LSB
 * 
 * Window is treated as a multi-word integer (Big Endian words).
 * Window[0] is MSB part.
 */
static void shift_window_left(uint32_t *window, size_t num_words, uint8_t new_bit) {
    for (size_t i = 0; i < num_words; i++) {
        uint32_t carry = 0;
        if (i < num_words - 1) {
            /* Get MSB of next word to shift into LSB of current */
            /* Word is 32-bit. MSB is bit 31. */
            carry = (window[i+1] >> 31) & 1;
        } else {
            /* For last word, shift in the new_bit */
            carry = new_bit;
        }
        window[i] = (window[i] << 1) | carry;
    }
}

/**
 * @brief XOR the window into the tag
 */
static void xor_tag(uint32_t *tag, const uint32_t *window, size_t num_words) {
    for (size_t i = 0; i < num_words; i++) {
        tag[i] ^= window[i];
    }
}

/**
 * @brief Process a single message bit
 */
static void process_message_bit(zuc256_mac_state_t *state, uint8_t bit) {
    size_t num_words = state->tag_bits / 32;

    /* Step 4: If m_i == 1, Tag ^= W_i */
    if (bit == 1) {
        xor_tag(state->tag, state->window, num_words);
    }

    /* Prepare Window for next step (W_{i+1}) */
    /* Shift window left and pull in next keystream bit (z_{2t+i}) */
    /* Note: We shift AFTER using the window for current bit */
    uint8_t next_k_bit = get_next_keystream_bit(state);
    shift_window_left(state->window, num_words, next_k_bit);
}


/* ============================================================================
 * Public API
 * ============================================================================ */

int zuc256_mac_init(zuc256_mac_state_t *state,
                    const uint8_t *key,
                    const uint8_t *iv,
                    size_t tag_bits) {
    if (state == NULL || key == NULL || iv == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /* Validate tag size */
    if (tag_bits != 32 && tag_bits != 64 && tag_bits != 128) {
        return ZUC256_ERROR_INVALID_SIZE;
    }

    state->tag_bits = tag_bits;
    state->initialized = 0;
    
    /* Select Constants */
    const uint8_t *d_constants = NULL;
    if (tag_bits == 32) d_constants = D_MAC_32;
    else if (tag_bits == 64) d_constants = D_MAC_64;
    else d_constants = D_MAC_128;

    /* Initialize ZUC Core with custom D */
    int ret = zuc256_init_with_d(key, iv, d_constants, &state->zuc_state);
    if (ret != ZUC256_SUCCESS) {
        return ret;
    }

    /* Reset accumulators */
    memset(state->tag, 0, sizeof(state->tag));
    memset(state->window, 0, sizeof(state->window));
    memset(state->buffer, 0, sizeof(state->buffer));
    state->buffer_bits = 0;
    
    /* Initialize Keystream State */
    state->current_k_word = 0;
    state->k_bit_index = 32; /* Force generation */

    /* Pre-fill Tag (Initial Value = z_0 ... z_{t-1}) */
    size_t num_words = tag_bits / 32;
    for (size_t w = 0; w < num_words; w++) {
        uint32_t word = 0;
        for (int b = 0; b < 32; b++) {
            /* Each word is built MSB first */
            word = (word << 1) | get_next_keystream_bit(state);
        }
        state->tag[w] = word;
    }

    /* Pre-fill Window (W_0 = z_t ... z_{2t-1}) */
    for (size_t w = 0; w < num_words; w++) {
        uint32_t word = 0;
        for (int b = 0; b < 32; b++) {
            word = (word << 1) | get_next_keystream_bit(state);
        }
        state->window[w] = word;
    }

    state->initialized = 1;
    return ZUC256_SUCCESS;
}

int zuc256_mac_update(zuc256_mac_state_t *state,
                       const uint8_t *data,
                       size_t data_bits) {
    if (state == NULL || data == NULL) return ZUC256_ERROR_NULL_PTR;
    if (!state->initialized) return ZUC256_ERROR_INVALID_STATE;
    if (data_bits == 0) return ZUC256_SUCCESS;

    for (size_t i = 0; i < data_bits; i++) {
        /* Extract bit from data, assume MSB first in byte */
        size_t byte_idx = i / 8;
        size_t bit_idx = i % 8;
        
        uint8_t bit = (data[byte_idx] >> (7 - bit_idx)) & 1;
        
        process_message_bit(state, bit);
    }

    return ZUC256_SUCCESS;
}

int zuc256_mac_final(zuc256_mac_state_t *state,
                      uint8_t *tag,
                      size_t tag_bits) {
    if (state == NULL || tag == NULL) return ZUC256_ERROR_NULL_PTR;
    if (!state->initialized) return ZUC256_ERROR_INVALID_STATE;
    if (tag_bits != state->tag_bits) return ZUC256_ERROR_INVALID_SIZE;
    
    /* Step 5: Final Step: Tag ^= W_L */
    /* Note: W_L is the current window after processing all L bits! */
    size_t num_words = state->tag_bits / 32;
    xor_tag(state->tag, state->window, num_words);

    /* Convert Tag words to Big Endian Bytes */
    for (size_t i = 0; i < num_words; i++) {
        uint32_t w = state->tag[i];
        tag[i*4 + 0] = (w >> 24) & 0xFF;
        tag[i*4 + 1] = (w >> 16) & 0xFF;
        tag[i*4 + 2] = (w >> 8) & 0xFF;
        tag[i*4 + 3] = (w) & 0xFF;
    }

    /* Clear state */
    zuc256_mac_state_clear(state);
    return ZUC256_SUCCESS;
}

int zuc256_mac(const uint8_t *key,
               const uint8_t *iv,
               const uint8_t *data,
               size_t data_bits,
               uint8_t *tag,
               size_t tag_bits) {
    zuc256_mac_state_t state;
    int ret;

    ret = zuc256_mac_init(&state, key, iv, tag_bits);
    if (ret != ZUC256_SUCCESS) return ret;

    ret = zuc256_mac_update(&state, data, data_bits);
    if (ret != ZUC256_SUCCESS) {
        zuc256_mac_state_clear(&state);
        return ret;
    }

    ret = zuc256_mac_final(&state, tag, tag_bits);
    return ret;
}

int zuc256_mac_state_clear(zuc256_mac_state_t *state) {
    if (state == NULL) return ZUC256_ERROR_NULL_PTR;
    volatile uint8_t *p = (volatile uint8_t *)state;
    size_t n = sizeof(zuc256_mac_state_t);
    while (n--) *p++ = 0;
    return ZUC256_SUCCESS;
}
