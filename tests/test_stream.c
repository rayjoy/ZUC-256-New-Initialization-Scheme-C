/**
 * @file test_stream.c
 * @brief Test ZUC-256 Stream Encryption Interface / 测试 ZUC-256 流式加密接口
 *
 * 本文件包含流式加密接口的综合测试。
 * This file contains comprehensive tests for stream encryption interface.
 *
 * 测试用例 / Test Cases:
 *   1. Basic encryption and decryption / 基本加密和解密
 *   2. In-place encryption / 原地加密
 *   3. NULL pointer validation / 空指针验证
 *   4. Different keys produce different ciphertexts / 不同密钥产生不同密文
 *   5. Long data encryption (100 bytes) / 长数据加密（100 字节）
 *   6. Different IVs produce different keystreams / 不同 IV 产生不同密钥流
 *
 * @date 2026-01-31
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/zuc256_stream.h"
#include "../src/zuc256_core.h"

/* ============================================================================
 * Test Helper Macros and Variables
 * 测试辅助宏和变量
 * ============================================================================ */

/**
 * @brief Test result tracking / 测试结果跟踪
 */
static int tests_passed = 0;
static int tests_failed = 0;

/**
 * @brief Assert that a function return value indicates success
 *        断言函数返回值表示成功
 *
 * @param ret   Function return value / 函数返回值
 * @param msg   Test description message / 测试描述消息
 */
#define TEST_ASSERT_SUCCESS(ret, msg) \
    do { \
        if ((ret) != ZUC256_SUCCESS) { \
            printf("  FAIL: %s (error code: %d)\n", msg, ret); \
            tests_failed++; \
            return 1; \
        } \
    } while(0)

/**
 * @brief Record a successful test / 记录成功的测试
 *
 * Automatically increments passed counter and prints success message
 * 自动增加通过计数器并打印成功消息
 */
#define TEST_RECORD() \
    do { \
        tests_passed++; \
        printf("  PASS: %s\n", __FUNCTION__); \
    } while(0)

/* ============================================================================
 * Test Case 1: Basic Encryption and Decryption
 * 测试用例 1：基本加密和解密
 * ============================================================================ */

/**
 * @brief Test basic encryption and decryption functionality
 *        测试基本加密和解密功能
 *
 * 测试步骤 / Test Steps:
 *   1. Prepare test data (16-byte plaintext) / 准备测试数据（16 字节明文）
 *   2. Encrypt plaintext / 加密明文
 *   3. Decrypt ciphertext / 解密密文
 *   4. Verify decrypted data matches original plaintext
 *     验证解密后的数据与原始明文匹配
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_basic_encrypt_decrypt(void) {
    printf("\n=== Test 1: Basic Encryption and Decryption ===\n");
    printf("测试 1：基本加密和解密\n");

    /*
     * Prepare test data / 准备测试数据
     * - key: All zeros / 全零密钥
     * - iv: All zeros / 全零 IV
     * - plaintext: 16-byte ASCII string / 16 字节 ASCII 字符串
     */
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t plaintext[16] = "Hello World!!!!";  /* 16 bytes / 16 字节 */
    uint8_t ciphertext[16];
    uint8_t decrypted[16];

    /*
     * Step 1: Encrypt plaintext / 步骤 1：加密明文
     */
    int ret = zuc256_encrypt_stream(key, iv, plaintext, ciphertext, 16);
    TEST_ASSERT_SUCCESS(ret, "Encryption failed");

    /*
     * Step 2: Decrypt ciphertext / 步骤 2：解密密文
     */
    ret = zuc256_decrypt_stream(key, iv, ciphertext, decrypted, 16);
    TEST_ASSERT_SUCCESS(ret, "Decryption failed");

    /*
     * Step 3: Verify decrypted data matches original / 步骤 3：验证解密数据与原始数据匹配
     *
     * memcmp returns 0 if buffers are identical
     * 如果缓冲区相同，memcmp 返回 0
     */
    if (memcmp(plaintext, decrypted, 16) == 0) {
        /*
         * Test passed - display results / 测试通过 - 显示结果
         */
        printf("  Original:  %.16s\n", plaintext);
        printf("  Encrypted: 0x");
        for (int i = 0; i < 16; i++) {
            printf("%02X", ciphertext[i]);
        }
        printf("\n");
        printf("  Decrypted: %.16s\n", decrypted);
        TEST_RECORD();
        return 0;
    } else {
        /*
         * Test failed - decrypted data doesn't match / 测试失败 - 解密数据不匹配
         */
        printf("FAIL: Decrypted data doesn't match plaintext\n");
        printf("  Expected: %.16s\n", plaintext);
        printf("  Got:      %.16s\n", decrypted);
        tests_failed++;
        return 1;
    }
}

/* ============================================================================
 * Test Case 2: In-place Encryption
 * 测试用例 2：原地加密
 * ============================================================================ */

/**
 * @brief Test in-place encryption (input and output are same buffer)
 *        测试原地加密（输入和输出是同一缓冲区）
 *
 * 测试目的 / Test Purpose:
 *   Verify that encryption and decryption work correctly when
 *   the input and output pointers point to the same buffer.
 *   验证当输入和输出指针指向同一缓冲区时，加密和解密正常工作。
 *
 * 原地操作说明 / In-place Operation Note:
 *   This is a common optimization to reduce memory usage.
 *   这是减少内存使用的常见优化。
 *   Requires careful implementation to avoid data corruption.
 *   需要仔细实现以避免数据损坏。
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_inplace_encryption(void) {
    printf("\n=== Test 2: In-place Encryption ===\n");
    printf("测试 2：原地加密\n");

    /*
     * Prepare test data / 准备测试数据
     * - Use non-zero key to ensure actual encryption / 使用非零密钥确保真实加密
     * - data buffer will be used for both input and output
     *   data 缓冲区将同时用于输入和输出
     */
    uint8_t key[32] = {0x01, 0x02, 0x03, 0x04};  /* First 4 bytes non-zero / 前 4 字节非零 */
    uint8_t iv[16] = {0};
    uint8_t data[16] = "Test data!Test!";  /* 16 bytes / 16 字节 */

    /*
     * Display original data / 显示原始数据
     */
    printf("  Before: %.16s\n", data);

    /*
     * Step 1: Encrypt in-place / 步骤 1：原地加密
     *
     * Note: data pointer is used for both plaintext and ciphertext
     * 注意：data 指针同时用作明文和密文
     */
    int ret = zuc256_encrypt_stream(key, iv, data, data, 16);
    TEST_ASSERT_SUCCESS(ret, "In-place encryption failed");

    /*
     * Display encrypted data (should be ciphertext) / 显示加密后的数据（应该是密文）
     */
    printf("  Encrypted: 0x");
    for (int i = 0; i < 16; i++) {
        printf("%02X", data[i]);
    }
    printf("\n");

    /*
     * Step 2: Decrypt in-place / 步骤 2：原地解密
     *
     * data now contains ciphertext, decrypt it back to plaintext
     * data 现在包含密文，将其解密回明文
     */
    ret = zuc256_decrypt_stream(key, iv, data, data, 16);
    TEST_ASSERT_SUCCESS(ret, "In-place decryption failed");

    /*
     * Display restored data / 显示恢复的数据
     */
    printf("  After:   %.16s\n", data);

    /*
     * Step 3: Verify data was correctly restored / 步骤 3：验证数据已正确恢复
     */
    if (strcmp((char *)data, "Test data!Test!") == 0) {
        /*
         * Test passed - in-place operation worked correctly
         * 测试通过 - 原地操作正常工作
         */
        TEST_RECORD();
        return 0;
    } else {
        /*
         * Test failed - in-place operation corrupted data / 测试失败 - 原地操作损坏了数据
         */
        printf("FAIL: In-place operation corrupted data\n");
        printf("  Expected: 'Test data!Test!'\n");
        printf("  Got:      '%.16s'\n", data);
        tests_failed++;
        return 1;
    }
}

/* ============================================================================
 * Test Case 3: NULL Pointer Checks
 * 测试用例 3：空指针检查
 * ============================================================================ */

/**
 * @brief Test NULL pointer parameter validation
 *        测试空指针参数验证
 *
 * 测试目的 / Test Purpose:
 *   Verify that all NULL pointer parameters are properly detected
 *   and return appropriate error codes.
 *   验证所有空指针参数都被正确检测并返回适当的错误码。
 *
 * 测试场景 / Test Scenarios:
 *   - NULL key / NULL 密钥
 *   - NULL IV / NULL IV
 *   - NULL input (plaintext/ciphertext) / NULL 输入（明文/密文）
 *   - NULL output (ciphertext/plaintext) / NULL 输出（密文/明文）
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_null_pointers(void) {
    printf("\n=== Test 3: NULL Pointer Checks ===\n");
    printf("测试 3：空指针检查\n");

    /*
     * Prepare valid test data (all pointers valid except one being tested)
     * 准备有效的测试数据（所有指针有效，除了一个被测试的）
     */
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t data[16] = {0};

    /*
     * Test 1: NULL key / 测试 1：NULL 密钥
     */
    int ret = zuc256_encrypt_stream(NULL, iv, data, data, 16);
    if (ret == ZUC256_ERROR_NULL_PTR) {
        printf("  PASS: NULL key returns error\n");
    } else {
        printf("  FAIL: NULL key should return error, got: %d\n", ret);
        tests_failed++;
        return 1;
    }

    /*
     * Test 2: NULL IV / 测试 2：NULL IV
     */
    ret = zuc256_encrypt_stream(key, NULL, data, data, 16);
    if (ret == ZUC256_ERROR_NULL_PTR) {
        printf("  PASS: NULL IV returns error\n");
    } else {
        printf("  FAIL: NULL IV should return error, got: %d\n", ret);
        tests_failed++;
        return 1;
    }

    /*
     * Test 3: NULL input / 测试 3：NULL 输入
     */
    ret = zuc256_encrypt_stream(key, iv, NULL, data, 16);
    if (ret == ZUC256_ERROR_NULL_PTR) {
        printf("  PASS: NULL input returns error\n");
    } else {
        printf("  FAIL: NULL input should return error, got: %d\n", ret);
        tests_failed++;
        return 1;
    }

    /*
     * Test 4: NULL output / 测试 4：NULL 输出
     */
    ret = zuc256_encrypt_stream(key, iv, data, NULL, 16);
    if (ret == ZUC256_ERROR_NULL_PTR) {
        printf("  PASS: NULL output returns error\n");
        TEST_RECORD();
        return 0;
    } else {
        printf("  FAIL: NULL output should return error, got: %d\n", ret);
        tests_failed++;
        return 1;
    }
}

/* ============================================================================
 * Test Case 4: Different Keys Produce Different Ciphertexts
 * 测试用例 4：不同密钥产生不同密文
 * ============================================================================ */

/**
 * @brief Test that different keys produce different ciphertexts
 *        测试不同密钥产生不同密文
 *
 * 测试目的 / Test Purpose:
 *   Verify cryptographic property: changing the key should
 *   completely change the ciphertext (avalanche effect).
 *   验证加密属性：更改密钥应该完全改变密文（雪崩效应）。
 *
 * 安全性说明 / Security Note:
 *   If different keys produce similar ciphertexts, the cipher
 *   is broken. This test verifies basic cryptographic security.
 *   如果不同密钥产生相似密文，密码就被破坏了。此测试验证基本加密安全。
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_different_keystreams(void) {
    printf("\n=== Test 4: Different Keys Produce Different Ciphertexts ===\n");
    printf("测试 4：不同密钥产生不同密文\n");

    /*
     * Prepare test data with two different keys / 准备具有两个不同密钥的测试数据
     * - key1: All zeros / 全零密钥
     * - key2: All 0xFF / 全 0xFF 密钥
     * - Same plaintext and IV for both / 两者使用相同的明文和 IV
     *
     * Note: Use memset to ensure all bytes are initialized
     * 注意：使用 memset 确保所有字节都被初始化
     */
    uint8_t key1[32];
    uint8_t key2[32];
    uint8_t iv[16] = {0};
    uint8_t plaintext[8] = "Test123";  /* 8 bytes / 8 字节 */
    uint8_t ciphertext1[8];
    uint8_t ciphertext2[8];

    /* Initialize keys / 初始化密钥 */
    memset(key1, 0, 32);      /* All zeros / 全零 */
    memset(key2, 0xFF, 32);   /* All 0xFF / 全 0xFF */

    /*
     * Encrypt with key1 / 使用 key1 加密
     */
    zuc256_encrypt_stream(key1, iv, plaintext, ciphertext1, 8);

    /*
     * Encrypt with key2 / 使用 key2 加密
     */
    zuc256_encrypt_stream(key2, iv, plaintext, ciphertext2, 8);

    /*
     * Verify ciphertexts are different / 验证密文不同
     *
     * memcmp returns non-zero if buffers differ
     * 如果缓冲区不同，memcmp 返回非零
     */
    if (memcmp(ciphertext1, ciphertext2, 8) != 0) {
        /*
         * Test passed - different keys produce different ciphertexts
         * 测试通过 - 不同密钥产生不同密文
         */
        printf("  Ciphertext1: 0x");
        for (int i = 0; i < 8; i++) {
            printf("%02X", ciphertext1[i]);
        }
        printf("\n");
        printf("  Ciphertext2: 0x");
        for (int i = 0; i < 8; i++) {
            printf("%02X", ciphertext2[i]);
        }
        printf("\n");
        printf("  PASS: Different keys produce different ciphertexts\n");
        TEST_RECORD();
        return 0;
    } else {
        /*
         * Test failed - ciphertexts are identical (cipher broken!)
         * 测试失败 - 密文相同（密码被破坏！）
         */
        printf("  FAIL: Different keys should produce different ciphertexts\n");
        printf("  Ciphertext1: 0x");
        for (int i = 0; i < 8; i++) {
            printf("%02X", ciphertext1[i]);
        }
        printf("\n");
        printf("  Ciphertext2: 0x");
        for (int i = 0; i < 8; i++) {
            printf("%02X", ciphertext2[i]);
        }
        printf("\n");
        tests_failed++;
        return 1;
    }
}

/* ============================================================================
 * Test Case 5: Long Data Encryption
 * 测试用例 5：长数据加密
 * ============================================================================ */

/**
 * @brief Test encryption of longer data (100 bytes)
 *        测试较长数据（100 字节）的加密
 *
 * 测试目的 / Test Purpose:
 *   Verify that the stream cipher correctly handles data that
 *   is not a multiple of 4 bytes (tests remaining bytes handling).
 *   验证流密码正确处理不是 4 字节整数倍的数据（测试剩余字节处理）。
 *
 * 边界测试说明 / Boundary Test Note:
 *   - 100 bytes = 24 full words (96 bytes) + 4 remaining bytes
 *   - 100 字节 = 24 个完整字（96 字节）+ 4 个剩余字节
 *   - Tests both the main loop and the remaining bytes handling
 *   - 同时测试主循环和剩余字节处理
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_long_data_encryption(void) {
    printf("\n=== Test 5: Long Data Encryption (100 bytes) ===\n");
    printf("测试 5：长数据加密（100 字节）\n");

    /*
     * Prepare test data / 准备测试数据
     * - 100-byte plaintext with pattern / 100 字节明文，带模式
     * - Pattern: 0x00, 0x01, 0x02, ..., 0x63
     * - 模式：0x00, 0x01, 0x02, ..., 0x63
     */
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t plaintext[100];
    uint8_t ciphertext[100];
    uint8_t decrypted[100];

    /*
     * Fill plaintext with pattern (0x00 to 0x63) / 用模式填充明文（0x00 到 0x63）
     */
    for (int i = 0; i < 100; i++) {
        plaintext[i] = (uint8_t)(i & 0xFF);
    }

    /*
     * Step 1: Encrypt / 步骤 1：加密
     */
    int ret = zuc256_encrypt_stream(key, iv, plaintext, ciphertext, 100);
    TEST_ASSERT_SUCCESS(ret, "Long data encryption failed");

    /*
     * Step 2: Decrypt / 步骤 2：解密
     */
    ret = zuc256_decrypt_stream(key, iv, ciphertext, decrypted, 100);
    TEST_ASSERT_SUCCESS(ret, "Long data decryption failed");

    /*
     * Step 3: Verify all 100 bytes match / 步骤 3：验证所有 100 字节匹配
     */
    if (memcmp(plaintext, decrypted, 100) == 0) {
        /*
         * Test passed - all bytes correctly encrypted/decrypted
         * 测试通过 - 所有字节正确加密/解密
         */
        printf("  First 16 bytes of plaintext:  ");
        for (int i = 0; i < 16; i++) {
            printf("%02X ", plaintext[i]);
        }
        printf("\n");
        printf("  First 16 bytes of decrypted: ");
        for (int i = 0; i < 16; i++) {
            printf("%02X ", decrypted[i]);
        }
        printf("\n");
        printf("  PASS: 100-byte data encrypted and decrypted correctly\n");
        TEST_RECORD();
        return 0;
    } else {
        /*
         * Test failed - data doesn't match / 测试失败 - 数据不匹配
         */
        printf("  FAIL: Long data decryption doesn't match\n");
        tests_failed++;
        return 1;
    }
}

/* ============================================================================
 * Test Case 6: Different IVs Produce Different Keystreams
 * 测试用例 6：不同 IV 产生不同密钥流
 * ============================================================================ */

/**
 * @brief Test that different IVs produce different keystreams
 *        测试不同 IV 产生不同密钥流
 *
 * 测试目的 / Test Purpose:
 *   Verify cryptographic property: changing the IV should
 *   completely change the keystream (and thus ciphertext).
 *   验证加密属性：更改 IV 应该完全改变密钥流（从而改变密文）。
 *
 * 安全性说明 / Security Note:
 *   This is critical for security. If IV reuse produces related
 *   keystreams, it enables devastating attacks (e.g., XOR of two
 *   ciphertexts reveals XOR of two plaintexts).
 *   这对安全性至关重要。如果 IV 重用产生相关的密钥流，
 *   会启用毁灭性攻击（例如，两个密文的 XOR 揭示两个明文的 XOR）。
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_different_ivs(void) {
    printf("\n=== Test 6: Different IVs Produce Different Keystreams ===\n");
    printf("测试 6：不同 IV 产生不同密钥流\n");

    /*
     * Prepare test data with two different IVs / 准备具有两个不同 IV 的测试数据
     * - Same key for both / 两者使用相同的密钥
     * - iv1: All zeros / 全零 IV
     * - iv2: All 0xFF / 全 0xFF IV
     * - Same plaintext / 相同的明文
     */
    uint8_t key[32] = {0};
    uint8_t iv1[16] = {0};
    uint8_t iv2[16] = {0xFF};  /* All 0xFF bytes / 全 0xFF 字节 */
    uint8_t plaintext[8] = "Test123";
    uint8_t ciphertext1[8];
    uint8_t ciphertext2[8];

    /*
     * Encrypt with iv1 / 使用 iv1 加密
     */
    zuc256_encrypt_stream(key, iv1, plaintext, ciphertext1, 8);

    /*
     * Encrypt with iv2 / 使用 iv2 加密
     */
    zuc256_encrypt_stream(key, iv2, plaintext, ciphertext2, 8);

    /*
     * Verify ciphertexts are different / 验证密文不同
     */
    if (memcmp(ciphertext1, ciphertext2, 8) != 0) {
        /*
         * Test passed - different IVs produce different keystreams
         * 测试通过 - 不同 IV 产生不同密钥流
         */
        printf("  Ciphertext1 (IV=0):     0x");
        for (int i = 0; i < 8; i++) {
            printf("%02X", ciphertext1[i]);
        }
        printf("\n");
        printf("  Ciphertext2 (IV=0xFF): 0x");
        for (int i = 0; i < 8; i++) {
            printf("%02X", ciphertext2[i]);
        }
        printf("\n");
        printf("  PASS: Different IVs produce different keystreams\n");
        TEST_RECORD();
        return 0;
    } else {
        /*
         * Test failed - IV doesn't affect keystream (catastrophic security failure!)
         * 测试失败 - IV 不影响密钥流（灾难性安全故障！）
         */
        printf("  FAIL: Different IVs should produce different ciphertexts\n");
        printf("  This indicates a critical security vulnerability!\n");
        tests_failed++;
        return 1;
    }
}

/* ============================================================================
 * Main Test Runner
 * 主测试运行器
 * ============================================================================ */

/**
 * @brief Main test runner
 *        主测试运行器
 *
 * Executes all test cases and reports results.
 * 执行所有测试用例并报告结果。
 *
 * @return 0 if all tests pass, 1 if any test fails
 *         如果所有测试通过返回 0，任何测试失败返回 1
 *
 * @date 2026-01-31
 */
int main(void) {
    printf("========================================\n");
    printf("ZUC-256 Stream Encryption Interface Tests\n");
    printf("ZUC-256 流式加密接口测试\n");
    printf("========================================\n");

    /*
     * Run all test cases / 运行所有测试用例
     *
     * Note: Tests are designed to stop early on failure to
     *       help identify the specific issue.
     * 注意：测试设计为在失败时早期停止，以帮助识别具体问题。
     */
    test_basic_encrypt_decrypt();
    test_inplace_encryption();
    test_null_pointers();
    test_different_keystreams();
    test_long_data_encryption();
    test_different_ivs();

    /*
     * Print summary / 打印总结
     */
    printf("\n========================================\n");
    printf("TEST SUMMARY / 测试总结\n");
    printf("========================================\n");
    printf("Tests Passed: %d / 通过: %d\n", tests_passed, tests_passed);
    printf("Tests Failed: %d / 失败: %d\n", tests_failed, tests_failed);
    printf("Total Tests:  %d / 总计:  %d\n", tests_passed + tests_failed, tests_passed + tests_failed);

    /*
     * Return exit code based on test results / 根据测试结果返回退出码
     * - 0: All tests passed / 所有测试通过
     * - 1: Some tests failed / 部分测试失败
     */
    if (tests_failed == 0) {
        printf("\n✓ All tests PASSED! / 所有测试通过！\n");
        return 0;
    } else {
        printf("\n✗ Some tests FAILED / 部分测试失败\n");
        return 1;
    }
}
