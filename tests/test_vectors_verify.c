/**
 * @file test_vectors_verify.c
 * @brief ZUC-256 Test Vector Verification / ZUC-256 测试向量验证
 *
 * 本文件使用官方测试向量验证 ZUC-256 实现的正确性。
 * This file verifies the correctness of ZUC-256 implementation using official test vectors.
 *
 * @date 2026-01-31
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/zuc256_core.h"

/* Test vectors from PDF (Page 7) */
static const uint32_t test_vectors_zero_key_iv[20] = {
    0x0234e932, 0xf0c22292, 0x38853662, 0xaa624def, 0x7f99a4c7,
    0xe47a0282, 0xb2fde38d, 0xf4cb89c5, 0x3c17ab18, 0x87ef5093,
    0x15c53d45, 0xaf1de542, 0x7d278dbb, 0x839af54e, 0xe9375674,
    0x01d3207e, 0x7f1d6fb3, 0xb5770472, 0xc4f98e41, 0x637788d9
};

static const uint32_t test_vectors_ff_key_iv[20] = {
    0x3985e2af, 0x3533d429, 0x338580f0, 0xe0d80ce9, 0x0649e5be,
    0x4961b8a2, 0xd23a44d3, 0x9c18ce98, 0x75f7c424, 0x082ecf47,
    0xe1d384b8, 0x91ace320, 0xe46f0b16, 0xcf903c77, 0xf097f1a9,
    0x4bcb2079, 0xfb5c6cc1, 0x6e9f3e05, 0x6eff3261, 0x89ea0373
};

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            printf("  FAIL: %s\n", msg); \
            tests_failed++; \
            return 1; \
        } \
    } while(0)

#define TEST_RECORD() \
    do { \
        tests_passed++; \
        printf("  PASS: %s\n", __FUNCTION__); \
    } while(0)

/**
 * @brief Test Vector A: All-zero key and IV
 *        测试向量 A：全零密钥和 IV
 */
static int test_vector_a(void) {
    printf("\n=== Test Vector A: All-zero key and IV ===\n");
    printf("测试向量 A：全零密钥和 IV\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream[20];
    zuc256_state_t state;
    int ret;

    ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization failed");

    ret = zuc256_generate_keystream(&state, keystream, 20);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Keystream generation failed");

    for (int i = 0; i < 20; i++) {
        TEST_ASSERT(keystream[i] == test_vectors_zero_key_iv[i],
                   "Keystream mismatch at index");
    }

    printf("    First 5 words: %08X %08X %08X %08X %08X\n",
           keystream[0], keystream[1], keystream[2], keystream[3], keystream[4]);

    TEST_RECORD();
    return 0;
}

/**
 * @brief Test Vector B: All-FF key and IV
 *        测试向量 B：Key=FF, IV=FF
 */
static int test_vector_b(void) {
    printf("\n=== Test Vector B: All-FF key and IV ===\n");
    printf("测试向量 B：全0xFF密钥和 IV\n");

    uint8_t key[32];
    uint8_t iv[16];
    uint32_t keystream[20];
    zuc256_state_t state;
    int ret;

    /* Initialize key and IV with 0xFF */
    memset(key, 0xFF, 32);
    memset(iv, 0xFF, 16);

    ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization failed");

    ret = zuc256_generate_keystream(&state, keystream, 20);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Keystream generation failed");

    for (int i = 0; i < 20; i++) {
        TEST_ASSERT(keystream[i] == test_vectors_ff_key_iv[i],
                   "Keystream mismatch at index");
    }

    printf("    First 5 words: %08X %08X %08X %08X %08X\n",
           keystream[0], keystream[1], keystream[2], keystream[3], keystream[4]);

    TEST_RECORD();
    return 0;
}



/**
 * @brief Test determinism: same inputs produce same outputs
 *        测试确定性：相同输入产生相同输出
 */
static int test_determinism(void) {
    printf("\n=== Test: Determinism ===\n");
    printf("测试：确定性\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint32_t keystream1[20], keystream2[20];
    zuc256_state_t state;
    int ret;

    ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "First initialization failed");

    ret = zuc256_generate_keystream(&state, keystream1, 20);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "First keystream generation failed");

    ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Second initialization failed");

    ret = zuc256_generate_keystream(&state, keystream2, 20);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Second keystream generation failed");

    for (int i = 0; i < 20; i++) {
        TEST_ASSERT(keystream1[i] == keystream2[i],
                   "Keystream should be deterministic");
    }

    printf("    Same (key, IV) produces identical keystream\n");

    TEST_RECORD();
    return 0;
}

int main(void) {
    printf("\n");
    printf("========================================\n");
    printf("  ZUC-256 Test Vector Verification\n");
    printf("  ZUC-256 测试向量验证\n");
    printf("========================================\n");

    test_vector_a();
    test_vector_b();
    test_determinism();

    printf("\n========================================\n");
    printf("Test Summary / 测试总结\n");
    printf("========================================\n");
    printf("Passed / 通过: %d\n", tests_passed);
    printf("Failed / 失败: %d\n", tests_failed);
    printf("Total / 总计: %d\n", tests_passed + tests_failed);
    printf("========================================\n");

    return tests_failed > 0 ? 1 : 0;
}
