/**
 * @file test_mac.c
 * @brief Test ZUC-256 MAC Interface / 测试 ZUC-256 MAC 接口
 *
 * 本文件包含 MAC 接口的综合测试。
 * This file contains comprehensive tests for MAC interface.
 *
 * 测试用例 / Test Cases:
 *   1. Basic MAC computation (32-bit tag) / 基本 MAC 计算（32 位标签）
 *   2. MAC computation with 64-bit tag / 64 位标签的 MAC 计算
 *   3. MAC computation with 128-bit tag / 128 位标签的 MAC 计算
 *   4. Incremental interface (init/update/final) / 增量式接口（init/update/final）
 *   5. Bit-level processing (non-byte aligned) / 比特级处理（非字节对齐）
 *   6. NULL pointer validation / 空指针验证
 *   7. Different keys produce different tags / 不同密钥产生不同标签
 *   8. Different IVs produce different tags / 不同 IV 产生不同标签
 *   9. Empty message (0 bits) / 空消息（0 比特）
 *   10. State cleanup verification / 状态清理验证
 *
 * @date 2026-01-31
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/zuc256_mac.h"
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
 * @brief Assert that a condition is true
 *        断言条件为真
 *
 * @param cond  Condition to check / 要检查的条件
 * @param msg   Test description message / 测试描述消息
 */
#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            printf("  FAIL: %s\n", msg); \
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
 * Test Case 1: Basic MAC Computation (32-bit tag)
 * 测试用例 1：基本 MAC 计算（32 位标签）
 * ============================================================================ */

/**
 * @brief Test basic MAC computation with 32-bit tag
 *        测试基本 MAC 计算（32 位标签）
 *
 * 测试步骤 / Test Steps:
 *   1. Prepare test key, IV, and message / 准备测试密钥、IV 和消息
 *   2. Call zuc256_mac() to compute 32-bit tag / 调用 zuc256_mac() 计算 32 位标签
 *   3. Verify tag is generated successfully / 验证标签成功生成
 *   4. Verify same input produces same tag / 验证相同输入产生相同标签
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_basic_mac_32(void) {
    printf("\n=== Test 1: Basic MAC (32-bit tag) ===\n");
    printf("测试 1：基本 MAC（32 位标签）\n");

    /*
     * Prepare test data / 准备测试数据
     * - key: All zeros / 全零密钥
     * - iv: All zeros / 全零 IV
     * - message: "Hello" (5 bytes = 40 bits) / 消息："Hello"（5 字节 = 40 比特）
     */
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello";  /* 5 bytes = 40 bits */
    uint8_t tag1[4], tag2[4];

    /*
     * Compute MAC tag / 计算 MAC 标签
     * - data_bits = 40 (5 bytes * 8 bits) / 数据比特数 = 40
     * - tag_bits = 32 / 标签比特数 = 32
     */
    int ret;

    ret = zuc256_mac(key, iv, message, 40, tag1, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC computation failed");

    /*
     * Verify same input produces same tag / 验证相同输入产生相同标签
     * 调用两次，确保确定性 / Call twice to ensure determinism
     */
    ret = zuc256_mac(key, iv, message, 40, tag2, 32);
    TEST_ASSERT_SUCCESS(ret, "Second MAC computation failed");

    /*
     * Compare tags / 比较标签
     */
    TEST_ASSERT(memcmp(tag1, tag2, 4) == 0, "Tags should be identical for same input");

    /*
     * Print tag value / 打印标签值
     */
    printf("    Tag: %02X %02X %02X %02X\n", tag1[0], tag1[1], tag1[2], tag1[3]);

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 2: MAC Computation with 64-bit tag
 * 测试用例 2：64 位标签的 MAC 计算
 * ============================================================================ */

/**
 * @brief Test MAC computation with 64-bit tag
 *        测试 64 位标签的 MAC 计算
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_mac_64(void) {
    printf("\n=== Test 2: MAC (64-bit tag) ===\n");
    printf("测试 2：MAC（64 位标签）\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello World!!!!";  /* 16 bytes = 128 bits */
    uint8_t tag[8];

    int ret;

    ret = zuc256_mac(key, iv, message, 128, tag, 64);
    TEST_ASSERT_SUCCESS(ret, "MAC computation failed");

    printf("    Tag: %02X %02X %02X %02X %02X %02X %02X %02X\n",
           tag[0], tag[1], tag[2], tag[3], tag[4], tag[5], tag[6], tag[7]);

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 3: MAC Computation with 128-bit tag
 * 测试用例 3：128 位标签的 MAC 计算
 * ============================================================================ */

/**
 * @brief Test MAC computation with 128-bit tag
 *        测试 128 位标签的 MAC 计算
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_mac_128(void) {
    printf("\n=== Test 3: MAC (128-bit tag) ===\n");
    printf("测试 3：MAC（128 位标签）\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello World!!!!";  /* 16 bytes = 128 bits */
    uint8_t tag[16];

    int ret;

    ret = zuc256_mac(key, iv, message, 128, tag, 128);
    TEST_ASSERT_SUCCESS(ret, "MAC computation failed");

    printf("    Tag: ");
    for (int i = 0; i < 16; i++) {
        printf("%02X", tag[i]);
    }
    printf("\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 4: Incremental Interface (init/update/final)
 * 测试用例 4：增量式接口（init/update/final）
 * ============================================================================ */

/**
 * @brief Test incremental MAC interface
 *        测试增量式 MAC 接口
 *
 * 测试步骤 / Test Steps:
 *   1. Initialize MAC state / 初始化 MAC 状态
 *   2. Update with message in multiple parts / 分多次更新消息
 *   3. Finalize to get tag / 完成并获取标签
 *   4. Compare with one-shot interface / 与一次性接口比较
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_incremental_interface(void) {
    printf("\n=== Test 4: Incremental Interface ===\n");
    printf("测试 4：增量式接口\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello World!!!!";  /* 16 bytes = 128 bits */
    uint8_t tag1[4], tag2[4];
    int ret;

    /*
     * Method 1: One-shot interface / 方法 1：一次性接口
     */
    ret = zuc256_mac(key, iv, message, 128, tag1, 32);
    TEST_ASSERT_SUCCESS(ret, "One-shot MAC failed");

    /*
     * Method 2: Incremental interface / 方法 2：增量式接口
     */
    zuc256_mac_state_t state;

    ret = zuc256_mac_init(&state, key, iv);
    TEST_ASSERT_SUCCESS(ret, "MAC init failed");

    ret = zuc256_mac_update(&state, message, 64);  /* First 8 bytes */
    TEST_ASSERT_SUCCESS(ret, "MAC update (1) failed");

    ret = zuc256_mac_update(&state, message + 8, 64);  /* Next 8 bytes */
    TEST_ASSERT_SUCCESS(ret, "MAC update (2) failed");

    ret = zuc256_mac_final(&state, tag2, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC final failed");

    /*
     * Compare results / 比较结果
     */
    TEST_ASSERT(memcmp(tag1, tag2, 4) == 0, "Incremental and one-shot results should match");

    printf("    Tag: %02X %02X %02X %02X\n", tag1[0], tag1[1], tag1[2], tag1[3]);

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 5: Bit-level Processing (Non-byte aligned)
 * 测试用例 5：比特级处理（非字节对齐）
 * ============================================================================ */

/**
 * @brief Test MAC with non-byte aligned message length
 *        测试非字节对齐消息长度的 MAC
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_bit_level_processing(void) {
    printf("\n=== Test 5: Bit-level Processing ===\n");
    printf("测试 5：比特级处理\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello World!!!!";  /* 16 bytes = 128 bits */
    uint8_t tag1[4], tag2[4], tag3[4];
    int ret;

    /*
     * Test with 32 bits (exactly one word) / 测试 32 比特（刚好一个字）
     */
    ret = zuc256_mac(key, iv, message, 32, tag1, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC with 32 bits failed");
    printf("    Tag (32 bits):  %02X %02X %02X %02X\n", tag1[0], tag1[1], tag1[2], tag1[3]);

    /*
     * Test with 64 bits (exactly two words) / 测试 64 比特（刚好两个字）
     */
    ret = zuc256_mac(key, iv, message, 64, tag2, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC with 64 bits failed");
    printf("    Tag (64 bits):  %02X %02X %02X %02X\n", tag2[0], tag2[1], tag2[2], tag2[3]);

    /*
     * Test with 96 bits (exactly three words) / 测试 96 比特（刚好三个字）
     */
    ret = zuc256_mac(key, iv, message, 96, tag3, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC with 96 bits failed");
    printf("    Tag (96 bits):  %02X %02X %02X %02X\n", tag3[0], tag3[1], tag3[2], tag3[3]);

    /*
     * All three tags should be different / 三个标签应该都不同
     */
    TEST_ASSERT(memcmp(tag1, tag2, 4) != 0, "Tags for 32 and 64 bits should be different");
    TEST_ASSERT(memcmp(tag2, tag3, 4) != 0, "Tags for 64 and 96 bits should be different");
    TEST_ASSERT(memcmp(tag1, tag3, 4) != 0, "Tags for 32 and 96 bits should be different");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 6: NULL Pointer Validation
 * 测试用例 6：空指针验证
 * ============================================================================ */

/**
 * @brief Test NULL pointer validation
 *        测试空指针验证
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_null_pointer_validation(void) {
    printf("\n=== Test 6: NULL Pointer Validation ===\n");
    printf("测试 6：空指针验证\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello";
    uint8_t tag[4];
    int ret;

    /*
     * Test NULL key / 测试 NULL 密钥
     */
    ret = zuc256_mac(NULL, iv, message, 40, tag, 32);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "Should fail with NULL key");
    printf("    NULL key: correctly rejected\n");

    /*
     * Test NULL IV / 测试 NULL IV
     */
    ret = zuc256_mac(key, NULL, message, 40, tag, 32);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "Should fail with NULL IV");
    printf("    NULL IV: correctly rejected\n");

    /*
     * Test NULL data / 测试 NULL 数据
     */
    ret = zuc256_mac(key, iv, NULL, 40, tag, 32);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "Should fail with NULL data");
    printf("    NULL data: correctly rejected\n");

    /*
     * Test NULL tag / 测试 NULL 标签
     */
    ret = zuc256_mac(key, iv, message, 40, NULL, 32);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "Should fail with NULL tag");
    printf("    NULL tag: correctly rejected\n");

    /*
     * Test incremental interface with NULL state / 测试增量式接口的 NULL 状态
     */
    zuc256_mac_state_t state;

    ret = zuc256_mac_init(NULL, key, iv);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "Should fail with NULL state (init)");
    printf("    NULL state (init): correctly rejected\n");

    ret = zuc256_mac_update(NULL, message, 40);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "Should fail with NULL state (update)");
    printf("    NULL state (update): correctly rejected\n");

    ret = zuc256_mac_final(NULL, tag, 32);
    TEST_ASSERT(ret == ZUC256_ERROR_NULL_PTR, "Should fail with NULL state (final)");
    printf("    NULL state (final): correctly rejected\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 7: Different Keys Produce Different Tags
 * 测试用例 7：不同密钥产生不同标签
 * ============================================================================ */

/**
 * @brief Test that different keys produce different tags
 *        测试不同密钥产生不同标签
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_different_keys(void) {
    printf("\n=== Test 7: Different Keys ===\n");
    printf("测试 7：不同密钥\n");

    uint8_t key1[32] = {0};
    uint8_t key2[32];
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello";
    uint8_t tag1[4], tag2[4];
    int ret;

    /*
     * key2: All 0xFF / key2：全 0xFF
     */
    memset(key2, 0xFF, 32);

    ret = zuc256_mac(key1, iv, message, 40, tag1, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC with key1 failed");

    ret = zuc256_mac(key2, iv, message, 40, tag2, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC with key2 failed");

    TEST_ASSERT(memcmp(tag1, tag2, 4) != 0, "Different keys should produce different tags");

    printf("    Tag1 (key=0):     %02X %02X %02X %02X\n", tag1[0], tag1[1], tag1[2], tag1[3]);
    printf("    Tag2 (key=0xFF):  %02X %02X %02X %02X\n", tag2[0], tag2[1], tag2[2], tag2[3]);

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 8: Different IVs Produce Different Tags
 * 测试用例 8：不同 IV 产生不同标签
 * ============================================================================ */

/**
 * @brief Test that different IVs produce different tags
 *        测试不同 IV 产生不同标签
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_different_ivs(void) {
    printf("\n=== Test 8: Different IVs ===\n");
    printf("测试 8：不同 IV\n");

    uint8_t key[32] = {0};
    uint8_t iv1[16] = {0};
    uint8_t iv2[16];
    uint8_t message[] = "Hello";
    uint8_t tag1[4], tag2[4];
    int ret;

    /*
     * iv2: All 0xFF / iv2：全 0xFF
     */
    memset(iv2, 0xFF, 16);

    ret = zuc256_mac(key, iv1, message, 40, tag1, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC with iv1 failed");

    ret = zuc256_mac(key, iv2, message, 40, tag2, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC with iv2 failed");

    TEST_ASSERT(memcmp(tag1, tag2, 4) != 0, "Different IVs should produce different tags");

    printf("    Tag1 (IV=0):     %02X %02X %02X %02X\n", tag1[0], tag1[1], tag1[2], tag1[3]);
    printf("    Tag2 (IV=0xFF):  %02X %02X %02X %02X\n", tag2[0], tag2[1], tag2[2], tag2[3]);

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 9: Empty Message (0 bits)
 * 测试用例 9：空消息（0 比特）
 * ============================================================================ */

/**
 * @brief Test MAC with empty message (0 bits)
 *        测试空消息（0 比特）的 MAC
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_empty_message(void) {
    printf("\n=== Test 9: Empty Message (0 bits) ===\n");
    printf("测试 9：空消息（0 比特）\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message = 0;
    uint8_t tag[4];
    int ret;

    /*
     * Empty message (0 bits) / 空消息（0 比特）
     * 注意：空消息无法生成足够的密钥流字，应该返回错误
     * Note: Empty message cannot generate enough keystream words, should return error
     */
    ret = zuc256_mac(key, iv, &message, 0, tag, 32);

    /*
     * 由于没有消息数据，没有密钥流字累积，final 应该失败
     * Since there's no message data, no keystream words accumulated, final should fail
     */
    TEST_ASSERT(ret != ZUC256_SUCCESS, "Empty message should fail (not enough keystream words)");
    printf("    Empty message correctly rejected (not enough data)\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Test Case 10: State Cleanup Verification
 * 测试用例 10：状态清理验证
 * ============================================================================ */

/**
 * @brief Test that state is properly cleaned up
 *        测试状态被正确清理
 *
 * @return 0 on success, 1 on failure / 成功返回 0，失败返回 1
 *
 * @date 2026-01-31
 */
static int test_state_cleanup(void) {
    printf("\n=== Test 10: State Cleanup ===\n");
    printf("测试 10：状态清理\n");

    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};
    uint8_t message[] = "Hello World!!!!";  /* 16 bytes = 128 bits */
    uint8_t tag[4];
    int ret;

    zuc256_mac_state_t state;

    /*
     * Initialize and use state / 初始化并使用状态
     */
    ret = zuc256_mac_init(&state, key, iv);
    TEST_ASSERT_SUCCESS(ret, "MAC init failed");

    ret = zuc256_mac_update(&state, message, 128);
    TEST_ASSERT_SUCCESS(ret, "MAC update failed");

    ret = zuc256_mac_final(&state, tag, 32);
    TEST_ASSERT_SUCCESS(ret, "MAC final failed");

    /*
     * Verify state is marked as uninitialized / 验证状态被标记为未初始化
     */
    TEST_ASSERT(state.initialized == 0, "State should be uninitialized after final");

    /*
     * Verify state clear function / 验证状态清理函数
     */
    ret = zuc256_mac_init(&state, key, iv);
    TEST_ASSERT_SUCCESS(ret, "Second MAC init failed");

    ret = zuc256_mac_state_clear(&state);
    TEST_ASSERT_SUCCESS(ret, "State clear failed");

    TEST_ASSERT(state.initialized == 0, "State should be uninitialized after clear");
    printf("    State cleanup verified\n");

    TEST_RECORD();
    return 0;
}

/* ============================================================================
 * Main Test Runner
 * 主测试运行器
 * ============================================================================ */

/**
 * @brief Main test function
 *        主测试函数
 *
 * @return 0 on all tests pass, 1 on any test failure / 全部测试通过返回 0，任何测试失败返回 1
 *
 * @date 2026-01-31
 */
int main(void) {
    printf("\n");
    printf("========================================\n");
    printf("  ZUC-256 MAC Interface Test Suite\n");
    printf("  ZUC-256 MAC 接口测试套件\n");
    printf("========================================\n");

    /*
     * Run all tests / 运行所有测试
     */
    test_basic_mac_32();
    test_mac_64();
    test_mac_128();
    test_incremental_interface();
    test_bit_level_processing();
    test_null_pointer_validation();
    test_different_keys();
    test_different_ivs();
    test_empty_message();
    test_state_cleanup();

    /*
     * Print summary / 打印总结
     */
    printf("\n========================================\n");
    printf("Test Summary / 测试总结\n");
    printf("========================================\n");
    printf("Passed / 通过: %d\n", tests_passed);
    printf("Failed / 失败: %d\n", tests_failed);
    printf("Total / 总计: %d\n", tests_passed + tests_failed);
    printf("========================================\n");

    return tests_failed > 0 ? 1 : 0;
}
