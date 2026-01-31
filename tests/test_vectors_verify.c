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

/* Test vectors from test_vectors_128bit_iv.txt */
static const uint32_t test_vectors_zero_key_iv[20] = {
    0x9CAFF7CF, 0x433D966D, 0xC3B648D8, 0xE048FD8E,
    0x620E91C9, 0x958D9DAD, 0x224B2BEA, 0xBA9DAF46,
    0x81D339B8, 0x89A495F1, 0xD00B180E, 0x60B6C0A7,
    0xF526710B, 0xBBF45F84, 0xD3ABBD99, 0x3D84CFF3,
    0xF061D8EE, 0x77C2604B, 0x44F4F991, 0xDC7F009D
};

static const uint32_t test_vectors_specific_key_iv[20] = {
    0x7D5EFEBF, 0x1A77C322, 0xA51378D4, 0x04A9D29C,
    0x816E1C5B, 0x432E9192, 0x3756EB80, 0xC31F19CB,
    0x4E46D6DA, 0xA2A09E6D, 0x2C49B64F, 0x0F151140,
    0x4CEE2063, 0xA77C4F30, 0xF4D86717, 0x46F85673,
    0xC95D114D, 0x60051F2E, 0x46231618, 0x5AA125A1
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
 * @brief Test Vector B: Specific key and IV
 *        测试向量 B：特定密钥和 IV
 */
static int test_vector_b(void) {
    printf("\n=== Test Vector B: Specific key and IV ===\n");
    printf("测试向量 B：特定密钥和 IV\n");

    uint8_t key[32];
    uint8_t iv[16];
    uint32_t keystream[20];
    zuc256_state_t state;
    int ret;

    /* Initialize key: 0x00, 0x01, ..., 0x1F */
    for (int i = 0; i < 32; i++) {
        key[i] = i;
    }

    /* Initialize IV: 0xFF, 0xFE, ..., 0xF0 */
    for (int i = 0; i < 16; i++) {
        iv[i] = 0xFF - i;
    }

    ret = zuc256_init(key, iv, &state);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Initialization failed");

    ret = zuc256_generate_keystream(&state, keystream, 20);
    TEST_ASSERT(ret == ZUC256_SUCCESS, "Keystream generation failed");

    for (int i = 0; i < 20; i++) {
        TEST_ASSERT(keystream[i] == test_vectors_specific_key_iv[i],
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
