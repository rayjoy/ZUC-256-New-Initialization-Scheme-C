/*
 * ZUC-256 核心层测试
 * 验证文档给出的测试向量
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "zuc256_core.h"

/* 标准流加密用的di常量 */
static const uint8_t D_STREAM[16] = {
    0x64, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/* 测试向量A: K=全0, IV=全0 的前20个密钥流字 */
static const uint32_t expected_ks_a[20] = {
    0x0234e932, 0xf0c22292, 0x38853662, 0xaa624def, 0x7f99a4c7,
    0xe47a0282, 0xb2fde38d, 0xf4cb89c5, 0x3c17ab18, 0x87ef5093,
    0x15c53d45, 0xaf1de542, 0x7d278dbb, 0x839af54e, 0xe9375674,
    0x01d3207e, 0x7f1d6fb3, 0xb5770472, 0xc4f98e41, 0x637788d9
};

/* 测试向量B: K=全0xFF, IV=全0xFF 的前20个密钥流字 */
static const uint32_t expected_ks_b[20] = {
    0x3985e2af, 0x3533d429, 0x338580f0, 0xe0d80ce9, 0x0649e5be,
    0x4961b8a2, 0xd23a44d3, 0x9c18ce98, 0x75f7c424, 0x082ecf47,
    0xe1d384b8, 0x91ace320, 0xe46f0b16, 0xcf903c77, 0xf097f1a9,
    0x4bcb2079, 0xfb5c6cc1, 0x6e9f3e05, 0x6eff3261, 0x89ea0373
};

/* 测试密钥流生成 */
static int test_keystream(const char *name,
                          const uint8_t key[32],
                          const uint8_t iv[16],
                          const uint32_t expected[20])
{
    zuc256_ctx ctx;
    uint8_t keystream[80];  /* 20 words * 4 bytes */
    int pass = 1;

    printf("Testing %s...\n", name);

    /* 初始化 */
    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        printf("  FAIL: zuc256_init failed\n");
        return 0;
    }

    /* 生成密钥流 */
    if (zuc256_generate_keystream(&ctx, keystream, 80) != 0) {
        printf("  FAIL: zuc256_generate_keystream failed\n");
        zuc256_clear(&ctx);
        return 0;
    }

    /* 验证前20个字 */
    for (int i = 0; i < 20; i++) {
        uint32_t word = ((uint32_t)keystream[i*4] << 24) |
                        ((uint32_t)keystream[i*4+1] << 16) |
                        ((uint32_t)keystream[i*4+2] << 8) |
                        keystream[i*4+3];
        if (word != expected[i]) {
            printf("  FAIL: word[%d] = 0x%08x, expected 0x%08x\n",
                   i, word, expected[i]);
            pass = 0;
        }
    }

    zuc256_clear(&ctx);

    if (pass) {
        printf("  PASS\n");
    }
    return pass;
}

int main(void)
{
    int all_pass = 1;

    printf("ZUC-256 Core Layer Tests\n");
    printf("========================\n\n");

    /* 测试向量A: K=全0, IV=全0 */
    uint8_t key_a[32] = {0};
    uint8_t iv_a[16] = {0};
    if (!test_keystream("Keystream A (K=0, IV=0)", key_a, iv_a, expected_ks_a))
        all_pass = 0;

    printf("\n");

    /* 测试向量B: K=全0xFF, IV=全0xFF */
    uint8_t key_b[32];
    uint8_t iv_b[16];
    memset(key_b, 0xFF, 32);
    memset(iv_b, 0xFF, 16);
    if (!test_keystream("Keystream B (K=FF, IV=FF)", key_b, iv_b, expected_ks_b))
        all_pass = 0;

    printf("\n");

    if (all_pass) {
        printf("All core layer tests PASSED.\n");
        return 0;
    } else {
        printf("Some tests FAILED.\n");
        return 1;
    }
}
