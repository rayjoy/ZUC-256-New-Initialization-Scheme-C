/**
 * @file verify_mac_pdf.c
 * @brief Verify ZUC-256 MAC against PDF Test Vectors
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include "../src/zuc256_mac.h"

static int tests_passed = 0;
static int tests_failed = 0;

/* Helper to parse hex string (not needed if we use arrays) */

#define TEST_MAC(key, iv, msg, msg_len, expected_tag, tag_bits) \
    do { \
        uint8_t tag[16]; \
        int ret = zuc256_mac(key, iv, msg, msg_len * 8, tag, tag_bits); \
        if (ret != ZUC256_SUCCESS) { \
             printf("FAIL: MAC Error %d\n", ret); \
             tests_failed++; \
        } else if (memcmp(tag, expected_tag, tag_bits/8) != 0) { \
             printf("FAIL: Tag Mismatch for T=%zu\n", (size_t)tag_bits); \
             printf("Expected: "); \
             for(size_t i=0; i<tag_bits/8; i++) printf("%02X", expected_tag[i]); \
             printf("\nActual:   "); \
             for(size_t i=0; i<tag_bits/8; i++) printf("%02X", tag[i]); \
             printf("\n"); \
             tests_failed++; \
        } else { \
             printf("PASS: T=%zu\n", (size_t)tag_bits); \
             tests_passed++; \
        } \
    } while(0)

int main() {
    uint8_t key_zeros[32] = {0};
    uint8_t iv_zeros[16] = {0};
    
    uint8_t key_ff[32];
    memset(key_ff, 0xFF, 32);
    uint8_t iv_ff[16];
    memset(iv_ff, 0xFF, 16);

    uint8_t msg_zeros_400[50] = {0}; /* 400 bits = 50 bytes */
    
    uint8_t msg_11_4000[500];     /* 4000 bits = 500 bytes */
    memset(msg_11_4000, 0x11, 500); /* Assuming 0x11 pattern */

    printf("Verifying ZUC-256 MAC Vectors from PDF...\n");

    /* ============================================================
     * Set 1: Key=0, IV=0, Msg=Zeros(400 bits)
     * ============================================================ */
    printf("\nSet 1: Key=0, IV=0, Msg=Zeros(400 bits)\n");
    
    /* T=32: d51f12fc */
    uint8_t t32_1[] = {0xd5, 0x1f, 0x12, 0xfc};
    TEST_MAC(key_zeros, iv_zeros, msg_zeros_400, 50, t32_1, 32);

    /* T=64: 3f4aaa58 99158f4a */
    uint8_t t64_1[] = {0x3f, 0x4a, 0xaa, 0x58, 0x99, 0x15, 0x8f, 0x4a};
    TEST_MAC(key_zeros, iv_zeros, msg_zeros_400, 50, t64_1, 64);

    /* T=128: cf4bc324 7d0f6ae5 ce498d54 4556c247 */
    uint8_t t128_1[] = {0xcf, 0x4b, 0xc3, 0x24, 0x7d, 0x0f, 0x6a, 0xe5,
                        0xce, 0x49, 0x8d, 0x54, 0x45, 0x56, 0xc2, 0x47};
    TEST_MAC(key_zeros, iv_zeros, msg_zeros_400, 50, t128_1, 128);


    /* ============================================================
     * Set 2: Key=0, IV=0, Msg=0x11...(4000 bits)
     * ============================================================ */
    printf("\nSet 2: Key=0, IV=0, Msg=0x11(4000 bits)\n");
    
    /* T=32: 55f6c1a1 */
    uint8_t t32_2[] = {0x55, 0xf6, 0xc1, 0xa1};
    TEST_MAC(key_zeros, iv_zeros, msg_11_4000, 500, t32_2, 32);


    /* ============================================================
     * Set 3: Key=FF, IV=FF, Msg=Zeros(400 bits)
     * ============================================================ */
    printf("\nSet 3: Key=FF, IV=FF, Msg=Zeros(400 bits)\n");

    /* T=32: 5aea7964 */
    uint8_t t32_3[] = {0x5a, 0xea, 0x79, 0x64};
    TEST_MAC(key_ff, iv_ff, msg_zeros_400, 50, t32_3, 32);


    /* ============================================================
     * Set 4: Key=FF, IV=FF, Msg=0x11(4000 bits)
     * ============================================================ */
    printf("\nSet 4: Key=FF, IV=FF, Msg=0x11(4000 bits)\n");

    /* T=32: 06637506 */
    uint8_t t32_4[] = {0x06, 0x63, 0x75, 0x06};
    TEST_MAC(key_ff, iv_ff, msg_11_4000, 500, t32_4, 32);

    printf("\nSummary: %d Passed, %d Failed\n", tests_passed, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
