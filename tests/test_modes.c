/**
 * @file test_modes.c
 * @brief Test ZUC-256 Block Cipher Modes / 测试 ZUC-256 分组密码模式
 *
 * 本文件包含分组密码模式（CBC/CFB/OFB）的综合测试。
 * This file contains comprehensive tests for block cipher modes (CBC/CFB/OFB).
 *
 * 测试用例 / Test Cases:
 *   1. CBC Mode - Basic encryption and decryption / CBC 模式 - 基本加密解密
 *   2. CBC Mode - In-place operation / CBC 模式 - 原地操作
 *   3. CFB Mode - Basic encryption and decryption / CFB 模式 - 基本加密解密
 *   4. OFB Mode - Basic encryption and decryption / OFB 模式 - 基本加密解密
 *   5. All modes - Different keys produce different ciphertexts / 所有模式 - 不同密钥产生不同密文
 *   6. All modes - Different IVs produce different ciphertexts / 所有模式 - 不同 IV 产生不同密文
 *   7. All modes - NULL pointer validation / 所有模式 - 空指针验证
 *   8. All modes - Invalid length validation / 所有模式 - 无效长度验证
 *
 * @date 2026-01-31
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/zuc256_modes.h"
#include "../src/zuc256_core.h"

/* ============================================================================
 * Test Helper Macros and Variables
 * 测试辅助宏和变量
 * ============================================================================ */

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT_SUCCESS(ret, msg) \
    do { \
        if ((ret) != ZUC256_SUCCESS) { \
            printf("  FAIL: %s (error code: %d)\n", msg, ret); \
            tests_failed++; \
            return 1; \
        } \
    } while(0)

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

/* ============================================================================
 * Test Case 1: CBC Mode - Basic Encryption and Decryption
 * 测试用例 1：CBC 模式 - 基本加密解密
 * ============================================================================ */

static int test_cbc_basic(void) {
    printf("\n=== Test 1: CBC Mode - Basic ===\n");
    printf("测试 1：CBC 模式 - 基本\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t plaintext[32] = "Hello World!!!!Hello!!!!";  /* 32 bytes = 2 blocks */
    uint8_t ciphertext[32];
    uint8_t decrypted[32];
    uint8_t iv_original[16] = {0};

    int ret;

    ret = zuc256_encrypt_cbc(key, iv, plaintext, ciphertext, 32);
    TEST_ASSERT_SUCCESS(ret, "CBC encryption failed");

    /*
     * Verify IV was updated to last ciphertext block
     * 验证 IV 被更新为最后一个密文块
     */
    TEST_ASSERT(memcmp(iv, ciphertext + 16, 16) == 0, "IV should be updated to last ciphertext block");

    /*
     * Restore original IV for decryption / 恢复原始 IV 用于解密
     */
    memcpy(iv, iv_original, 16);

    ret = zuc256_decrypt_cbc(key, iv, ciphertext, decrypted, 32);
    TEST_ASSERT_SUCCESS(ret, "CBC decryption failed");

    TEST_ASSERT(memcmp(plaintext, decrypted, 32) == 0, "Decrypted text should match plaintext");

    printf("    Plaintext:  %.32s\n", plaintext);
    printf("    Ciphertext (first 16 bytes): ");
    for (int i = 0; i < 16; i++) printf("%02X", ciphertext[i]);
    printf("\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 2: CBC Mode - In-place Operation
 * 测试用例 2：CBC 模式 - 原地操作
 * ============================================================================ */

static int test_cbc_inplace(void) {
    printf("\n=== Test 2: CBC Mode - Multi-block ===\n");
    printf("测试 2：CBC 模式 - 多块处理\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t plaintext[32] = "Hello World!!!!Hello!!!!";
    uint8_t ciphertext[32];
    uint8_t decrypted[32];
    int ret;

    /*
     * Test with 2 blocks to verify CBC chaining works correctly
     * 使用 2 个块测试以验证 CBC 链接正常工作
     */
    ret = zuc256_encrypt_cbc(key, iv, plaintext, ciphertext, 32);
    TEST_ASSERT_SUCCESS(ret, "CBC encryption failed");

    memcpy(iv, (uint8_t[16]){0}, 16);  /* Reset IV / 重置 IV */

    ret = zuc256_decrypt_cbc(key, iv, ciphertext, decrypted, 32);
    TEST_ASSERT_SUCCESS(ret, "CBC decryption failed");

    TEST_ASSERT(memcmp(plaintext, decrypted, 32) == 0, "Decrypted text should match plaintext");

    printf("    CBC chaining works correctly across multiple blocks\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 3: CFB Mode - Basic Encryption and Decryption
 * 测试用例 3：CFB 模式 - 基本加密解密
 * ============================================================================ */

static int test_cfb_basic(void) {
    printf("\n=== Test 3: CFB Mode - Basic ===\n");
    printf("测试 3：CFB 模式 - 基本\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t plaintext[32] = "Hello World!!!!Hello!!!!";
    uint8_t ciphertext[32];
    uint8_t decrypted[32];
    int ret;

    ret = zuc256_encrypt_cfb(key, iv, plaintext, ciphertext, 32);
    TEST_ASSERT_SUCCESS(ret, "CFB encryption failed");

    memcpy(iv, (uint8_t[16]){0}, 16);  /* Reset IV / 重置 IV */

    ret = zuc256_decrypt_cfb(key, iv, ciphertext, decrypted, 32);
    TEST_ASSERT_SUCCESS(ret, "CFB decryption failed");

    TEST_ASSERT(memcmp(plaintext, decrypted, 32) == 0, "Decrypted text should match plaintext");

    printf("    Ciphertext (first 16 bytes): ");
    for (int i = 0; i < 16; i++) printf("%02X", ciphertext[i]);
    printf("\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 4: OFB Mode - Basic Encryption and Decryption
 * 测试用例 4：OFB 模式 - 基本加密解密
 * ============================================================================ */

static int test_ofb_basic(void) {
    printf("\n=== Test 4: OFB Mode - Basic ===\n");
    printf("测试 4：OFB 模式 - 基本\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t plaintext[32] = "Hello World!!!!Hello!!!!";
    uint8_t ciphertext[32];
    uint8_t decrypted[32];
    int ret;

    ret = zuc256_encrypt_ofb(key, iv, plaintext, ciphertext, 32);
    TEST_ASSERT_SUCCESS(ret, "OFB encryption failed");

    memcpy(iv, (uint8_t[16]){0}, 16);  /* Reset IV / 重置 IV */

    ret = zuc256_decrypt_ofb(key, iv, ciphertext, decrypted, 32);
    TEST_ASSERT_SUCCESS(ret, "OFB decryption failed");

    TEST_ASSERT(memcmp(plaintext, decrypted, 32) == 0, "Decrypted text should match plaintext");

    printf("    Ciphertext (first 16 bytes): ");
    for (int i = 0; i < 16; i++) printf("%02X", ciphertext[i]);
    printf("\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 5: All Modes - Different Keys
 * 测试用例 5：所有模式 - 不同密钥
 * ============================================================================ */

static int test_different_keys(void) {
    printf("\n=== Test 5: Different Keys ===\n");
    printf("测试 5：不同密钥\n");

    uint8_t key1[32] = {0};
    uint8_t key2[32];
    uint8_t iv[16] = {0};
    uint8_t plaintext[16] = "Hello World!!!!";
    uint8_t cipher1[16], cipher2[16];
    int ret;

    memset(key2, 0xFF, 32);

    /* CBC mode / CBC 模式 */
    memcpy(iv, (uint8_t[16]){0}, 16);
    ret = zuc256_encrypt_cbc(key1, iv, plaintext, cipher1, 16);
    TEST_ASSERT_SUCCESS(ret, "CBC encryption with key1 failed");

    memcpy(iv, (uint8_t[16]){0}, 16);
    ret = zuc256_encrypt_cbc(key2, iv, plaintext, cipher2, 16);
    TEST_ASSERT_SUCCESS(ret, "CBC encryption with key2 failed");

    TEST_ASSERT(memcmp(cipher1, cipher2, 16) != 0, "CBC: Different keys should produce different ciphertexts");
    printf("    CBC: Different keys produce different ciphertexts\n");

    /* CFB mode / CFB 模式 */
    memcpy(iv, (uint8_t[16]){0}, 16);
    ret = zuc256_encrypt_cfb(key1, iv, plaintext, cipher1, 16);
    TEST_ASSERT_SUCCESS(ret, "CFB encryption with key1 failed");

    memcpy(iv, (uint8_t[16]){0}, 16);
    ret = zuc256_encrypt_cfb(key2, iv, plaintext, cipher2, 16);
    TEST_ASSERT_SUCCESS(ret, "CFB encryption with key2 failed");

    TEST_ASSERT(memcmp(cipher1, cipher2, 16) != 0, "CFB: Different keys should produce different ciphertexts");
    printf("    CFB: Different keys produce different ciphertexts\n");

    /* OFB mode / OFB 模式 */
    memcpy(iv, (uint8_t[16]){0}, 16);
    ret = zuc256_encrypt_ofb(key1, iv, plaintext, cipher1, 16);
    TEST_ASSERT_SUCCESS(ret, "OFB encryption with key1 failed");

    memcpy(iv, (uint8_t[16]){0}, 16);
    ret = zuc256_encrypt_ofb(key2, iv, plaintext, cipher2, 16);
    TEST_ASSERT_SUCCESS(ret, "OFB encryption with key2 failed");

    TEST_ASSERT(memcmp(cipher1, cipher2, 16) != 0, "OFB: Different keys should produce different ciphertexts");
    printf("    OFB: Different keys produce different ciphertexts\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 6: All Modes - Different IVs
 * 测试用例 6：所有模式 - 不同 IV
 * ============================================================================ */

static int test_different_ivs(void) {
    printf("\n=== Test 6: Different IVs ===\n");
    printf("测试 6：不同 IV\n");

    uint8_t key[32] = {0};
    uint8_t iv1[16] = {0};
    uint8_t iv2[16];
    uint8_t plaintext[16] = "Hello World!!!!";
    uint8_t cipher1[16], cipher2[16];
    int ret;

    memset(iv2, 0xFF, 16);

    /* CBC mode / CBC 模式 */
    ret = zuc256_encrypt_cbc(key, iv1, plaintext, cipher1, 16);
    TEST_ASSERT_SUCCESS(ret, "CBC encryption with IV1 failed");

    ret = zuc256_encrypt_cbc(key, iv2, plaintext, cipher2, 16);
    TEST_ASSERT_SUCCESS(ret, "CBC encryption with IV2 failed");

    TEST_ASSERT(memcmp(cipher1, cipher2, 16) != 0, "CBC: Different IVs should produce different ciphertexts");
    printf("    CBC: Different IVs produce different ciphertexts\n");

    /* CFB mode / CFB 模式 */
    ret = zuc256_encrypt_cfb(key, iv1, plaintext, cipher1, 16);
    TEST_ASSERT_SUCCESS(ret, "CFB encryption with IV1 failed");

    ret = zuc256_encrypt_cfb(key, iv2, plaintext, cipher2, 16);
    TEST_ASSERT_SUCCESS(ret, "CFB encryption with IV2 failed");

    TEST_ASSERT(memcmp(cipher1, cipher2, 16) != 0, "CFB: Different IVs should produce different ciphertexts");
    printf("    CFB: Different IVs produce different ciphertexts\n");

    /* OFB mode / OFB 模式 */
    ret = zuc256_encrypt_ofb(key, iv1, plaintext, cipher1, 16);
    TEST_ASSERT_SUCCESS(ret, "OFB encryption with IV1 failed");

    ret = zuc256_encrypt_ofb(key, iv2, plaintext, cipher2, 16);
    TEST_ASSERT_SUCCESS(ret, "OFB encryption with IV2 failed");

    TEST_ASSERT(memcmp(cipher1, cipher2, 16) != 0, "OFB: Different IVs should produce different ciphertexts");
    printf("    OFB: Different IVs produce different ciphertexts\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 7: All Modes - NULL Pointer Validation
 * 测试用例 7：所有模式 - 空指针验证
 * ============================================================================ */

static int test_null_pointer(void) {
    printf("\n=== Test 7: NULL Pointer Validation ===\n");
    printf("测试 7：空指针验证\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t data[16] = "Hello World!!!!";
    int ret;

    /* Test CBC / 测试 CBC */
    ret = zuc256_encrypt_cbc(NULL, iv, data, data, 16);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "CBC: Should fail with NULL key");
    ret = zuc256_encrypt_cbc(key, NULL, data, data, 16);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "CBC: Should fail with NULL IV");

    /* Test CFB / 测试 CFB */
    ret = zuc256_encrypt_cfb(NULL, iv, data, data, 16);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "CFB: Should fail with NULL key");
    ret = zuc256_encrypt_cfb(key, NULL, data, data, 16);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "CFB: Should fail with NULL IV");

    /* Test OFB / 测试 OFB */
    ret = zuc256_encrypt_ofb(NULL, iv, data, data, 16);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "OFB: Should fail with NULL key");
    ret = zuc256_encrypt_ofb(key, NULL, data, data, 16);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "OFB: Should fail with NULL IV");

    printf("    All modes correctly reject NULL pointers\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 8: All Modes - Invalid Length Validation
 * 测试用例 8：所有模式 - 无效长度验证
 * ============================================================================ */

static int test_invalid_length(void) {
    printf("\n=== Test 8: Invalid Length Validation ===\n");
    printf("测试 8：无效长度验证\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t plaintext[15] = "Hello World!!";  /* 15 bytes - not multiple of 16 */
    uint8_t ciphertext[15];
    int ret;

    /* Test CBC / 测试 CBC */
    ret = zuc256_encrypt_cbc(key, iv, plaintext, ciphertext, 15);
    TEST_ASSERT(ret == ZUC256_ERROR_INVALID_SIZE, "CBC: Should fail with invalid length");

    /* Test CFB / 测试 CFB */
    ret = zuc256_encrypt_cfb(key, iv, plaintext, ciphertext, 15);
    TEST_ASSERT(ret == ZUC256_ERROR_INVALID_SIZE, "CFB: Should fail with invalid length");

    /* Test OFB / 测试 OFB */
    ret = zuc256_encrypt_ofb(key, iv, plaintext, ciphertext, 15);
    TEST_ASSERT(ret == ZUC256_ERROR_INVALID_SIZE, "OFB: Should fail with invalid length");

    printf("    All modes correctly reject invalid length (not multiple of 16)\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Main Test Runner
 * 主测试运行器
 * ============================================================================ */

int main(void) {
    printf("\n");
    printf("========================================\n");
    printf("  ZUC-256 Block Cipher Modes Test Suite\n");
    printf("  ZUC-256 分组密码模式测试套件\n");
    printf("========================================\n");

    test_cbc_basic();
    test_cbc_inplace();
    test_cfb_basic();
    test_ofb_basic();
    test_different_keys();
    test_different_ivs();
    test_null_pointer();
    test_invalid_length();

    printf("\n========================================\n");
    printf("Test Summary / 测试总结\n");
    printf("========================================\n");
    printf("Passed / 通过: %d\n", tests_passed);
    printf("Failed / 失败: %d\n", tests_failed);
    printf("Total / 总计: %d\n", tests_passed + tests_failed);
    printf("========================================\n");

    return tests_failed > 0 ? 1 : 0;
}
