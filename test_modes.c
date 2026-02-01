/*
 * ZUC-256 模式层测试
 * 验证 CBC/CFB/OFB 加密/解密的一致性
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "zuc256_modes.h"

/* 测试向量：随机 key/IV */
static const uint8_t test_key[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f
};

static const uint8_t test_iv[16] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f
};

/**
 * @brief 测试 CBC 模式加密/解密一致性
 */
static int test_cbc(void)
{
    uint8_t plaintext[64] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    uint8_t ciphertext[64];
    uint8_t decrypted[64];

    printf("  CBC encryption...\n");
    if (zuc256_encrypt_cbc(test_key, test_iv, plaintext, ciphertext, 64) != 0) {
        printf("    FAIL: encryption failed\n");
        return 0;
    }

    printf("  CBC decryption...\n");
    if (zuc256_decrypt_cbc(test_key, test_iv, ciphertext, decrypted, 64) != 0) {
        printf("    FAIL: decryption failed\n");
        return 0;
    }

    if (memcmp(plaintext, decrypted, 64) != 0) {
        printf("    FAIL: decrypted text doesn't match original\n");
        return 0;
    }

    printf("  PASS\n");
    return 1;
}

/**
 * @brief 测试 CFB 模式加密/解密一致性
 */
static int test_cfb(void)
{
    uint8_t plaintext[64] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    uint8_t ciphertext[64];
    uint8_t decrypted[64];

    printf("  CFB encryption...\n");
    if (zuc256_encrypt_cfb(test_key, test_iv, plaintext, ciphertext, 64) != 0) {
        printf("    FAIL: encryption failed\n");
        return 0;
    }

    printf("  CFB decryption...\n");
    if (zuc256_decrypt_cfb(test_key, test_iv, ciphertext, decrypted, 64) != 0) {
        printf("    FAIL: decryption failed\n");
        return 0;
    }

    if (memcmp(plaintext, decrypted, 64) != 0) {
        printf("    FAIL: decrypted text doesn't match original\n");
        return 0;
    }

    printf("  PASS\n");
    return 1;
}

/**
 * @brief 测试 OFB 模式加密/解密一致性
 */
static int test_ofb(void)
{
    uint8_t plaintext[64] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    uint8_t ciphertext[64];
    uint8_t decrypted[64];

    printf("  OFB encryption...\n");
    if (zuc256_encrypt_ofb(test_key, test_iv, plaintext, ciphertext, 64) != 0) {
        printf("    FAIL: encryption failed\n");
        return 0;
    }

    printf("  OFB decryption...\n");
    if (zuc256_decrypt_ofb(test_key, test_iv, ciphertext, decrypted, 64) != 0) {
        printf("    FAIL: decryption failed\n");
        return 0;
    }

    if (memcmp(plaintext, decrypted, 64) != 0) {
        printf("    FAIL: decrypted text doesn't match original\n");
        return 0;
    }

    printf("  PASS\n");
    return 1;
}

/**
 * @brief 测试零消息
 */
static int test_zero_message(void)
{
    uint8_t plaintext[16] = {0};
    uint8_t ciphertext[16];
    uint8_t decrypted[16];

    printf("  Zero message CBC...\n");
    if (zuc256_encrypt_cbc(test_key, test_iv, plaintext, ciphertext, 16) != 0) {
        printf("    FAIL: encryption failed\n");
        return 0;
    }
    if (zuc256_decrypt_cbc(test_key, test_iv, ciphertext, decrypted, 16) != 0) {
        printf("    FAIL: decryption failed\n");
        return 0;
    }
    if (memcmp(plaintext, decrypted, 16) != 0) {
        printf("    FAIL: decrypted text doesn't match original\n");
        return 0;
    }

    printf("  PASS\n");
    return 1;
}

/**
 * @brief 测试多块消息
 */
static int test_multi_block(void)
{
    uint8_t plaintext[48];  /* 3 blocks */
    uint8_t ciphertext[48];
    uint8_t decrypted[48];

    /* 填充测试数据 */
    for (size_t i = 0; i < 48; i++) {
        plaintext[i] = (uint8_t)(i * 17 + 31);
    }

    printf("  Multi-block (3 blocks) CBC...\n");
    if (zuc256_encrypt_cbc(test_key, test_iv, plaintext, ciphertext, 48) != 0) {
        printf("    FAIL: encryption failed\n");
        return 0;
    }
    if (zuc256_decrypt_cbc(test_key, test_iv, ciphertext, decrypted, 48) != 0) {
        printf("    FAIL: decryption failed\n");
        return 0;
    }
    if (memcmp(plaintext, decrypted, 48) != 0) {
        printf("    FAIL: decrypted text doesn't match original\n");
        return 0;
    }

    printf("  PASS\n");
    return 1;
}

int main(void)
{
    int all_pass = 1;

    printf("ZUC-256 Mode Tests\n");
    printf("==================\n\n");

    printf("CBC Mode:\n");
    if (!test_cbc()) all_pass = 0;
    printf("\n");

    printf("CFB Mode:\n");
    if (!test_cfb()) all_pass = 0;
    printf("\n");

    printf("OFB Mode:\n");
    if (!test_ofb()) all_pass = 0;
    printf("\n");

    printf("Zero Message:\n");
    if (!test_zero_message()) all_pass = 0;
    printf("\n");

    printf("Multi-Block:\n");
    if (!test_multi_block()) all_pass = 0;
    printf("\n");

    if (all_pass) {
        printf("All mode tests PASSED.\n");
        return 0;
    } else {
        printf("Some tests FAILED.\n");
        return 1;
    }
}
