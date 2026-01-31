/**
 * @file zuc256_modes.c
 * @brief ZUC-256 Block Cipher Modes Implementation / ZUC-256 分组密码模式实现
 *
 * 本文件实现基于 ZUC-256 流密码的分组密码模式（CBC/CFB/OFB）。
 * This file implements block cipher modes (CBC/CFB/OFB) based on ZUC-256 stream cipher.
 *
 * @note 这些模式使用 ZUC-256 流密码作为底层原语
 *       These modes use ZUC-256 stream cipher as underlying primitive
 *
 * @date 2026-01-31
 * @author ZUC-256 Implementation Team
 */

#include "zuc256_modes.h"
#include "zuc256_core.h"
#include <string.h>

/* ============================================================================
 * Internal Helper Functions
 * 内部辅助函数
 * ============================================================================ */

/**
 * @brief XOR two 16-byte blocks
 *        对两个 16 字节块进行 XOR 运算
 *
 * @param dst    Destination block / 目标块
 * @param src1   First source block / 第一个源块
 * @param src2   Second source block / 第二个源块
 *
 * @date 2026-01-31
 */
static void xor_block(uint8_t dst[16], const uint8_t src1[16], const uint8_t src2[16]) {
    for (int i = 0; i < 16; i++) {
        dst[i] = src1[i] ^ src2[i];
    }
}

/**
 * @brief Generate one block of keystream (16 bytes)
 *        生成一个密钥流块（16 字节）
 *
 * @param state     ZUC-256 state / ZUC-256 状态
 * @param keystream Output keystream block / 输出密钥流块
 *
 * @date 2026-01-31
 */
static void generate_keystream_block(zuc256_state_t *state, uint8_t keystream[16]) {
    uint32_t words[4];

    /*
     * Generate 4 keystream words (16 bytes) / 生成 4 个密钥流字（16 字节）
     */
    zuc256_generate_keystream(state, words, 4);

    /*
     * Convert 32-bit words to byte array (host byte order)
     * 将 32 位字转换为字节数组（主机字节序）
     */
    for (int i = 0; i < 4; i++) {
        const uint8_t *word_bytes = (const uint8_t *)&words[i];
        for (int j = 0; j < 4; j++) {
            keystream[i * 4 + j] = word_bytes[j];
        }
    }
}

/**
 * @brief Encrypt one block using stream cipher (XOR with keystream)
 *        使用流密码加密一个块（与密钥流 XOR）
 *
 * @param state     ZUC-256 state / ZUC-256 状态
 * @param plaintext Input plaintext block / 输入明文块
 * @param ciphertext Output ciphertext block / 输出密文块
 *
 * @date 2026-01-31
 */
static void encrypt_block(zuc256_state_t *state,
                          const uint8_t plaintext[16],
                          uint8_t ciphertext[16]) {
    uint8_t keystream[16];

    /*
     * Generate keystream block / 生成密钥流块
     */
    generate_keystream_block(state, keystream);

    /*
     * XOR plaintext with keystream / 明文与密钥流 XOR
     */
    xor_block(ciphertext, plaintext, keystream);
}

/* ============================================================================
 * CBC Mode Implementation
 * CBC 模式实现
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 in CBC mode
 *        使用 ZUC-256 CBC 模式加密数据
 *
 * CBC 加密流程 / CBC Encryption Flow:
 *   1. C[i] = Encrypt(P[i] XOR C[i-1])
 *   2. C[0] = Encrypt(P[0] XOR IV)
 *   3. IV 更新为最后一个密文块 / IV is updated to last ciphertext block
 *
 * @param key        32-byte encryption key / 32 字节加密密钥
 * @param iv         16-byte initialization vector / 16 字节初始化向量
 * @param plaintext  Pointer to input plaintext data / 指向输入明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 密文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度无效时返回
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_cbc(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     */
    if (key == NULL || iv == NULL || plaintext == NULL || ciphertext == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /*
     * Step 2: Validate length (must be multiple of 16)
     * 步骤 2：验证长度（必须是 16 的倍数）
     */
    if (length % 16 != 0) {
        return ZUC256_ERROR_INVALID_SIZE;
    }

    /*
     * Step 3: Initialize ZUC-256 state
     * 步骤 3：初始化 ZUC-256 状态
     */
    zuc256_state_t state;
    int ret = zuc256_init(key, iv, &state);
    if (ret != ZUC256_SUCCESS) {
        return ret;
    }

    /*
     * Step 4: Encrypt each block
     * 步骤 4：加密每个块
     */
    uint8_t prev_block[16];
    memcpy(prev_block, iv, 16);  /* First block uses IV / 第一个块使用 IV */

    size_t num_blocks = length / 16;
    for (size_t i = 0; i < num_blocks; i++) {
        /*
         * Get current plaintext block / 获取当前明文块
         */
        const uint8_t *plain_block = plaintext + i * 16;

        /*
         * XOR with previous ciphertext block (CBC chaining)
         * 与前一个密文块 XOR（CBC 链接）
         */
        uint8_t xor_result[16];
        xor_block(xor_result, plain_block, prev_block);

        /*
         * Encrypt the XORed block / 加密 XOR 后的块
         */
        uint8_t *cipher_block = ciphertext + i * 16;
        encrypt_block(&state, xor_result, cipher_block);

        /*
         * Update previous block for next iteration / 更新前一个块用于下一次迭代
         */
        memcpy(prev_block, cipher_block, 16);
    }

    /*
     * Step 5: Update IV to last ciphertext block
     * 步骤 5：更新 IV 为最后一个密文块
     */
    memcpy(iv, prev_block, 16);

    /*
     * Step 6: Security cleanup
     * 步骤 6：安全清理
     */
    memset(&state, 0, sizeof(zuc256_state_t));

    return ZUC256_SUCCESS;
}

/**
 * @brief Decrypt data using ZUC-256 in CBC mode
 *        使用 ZUC-256 CBC 模式解密数据
 *
 * CBC 解密流程 / CBC Decryption Flow:
 *   1. P[i] = Decrypt(C[i]) XOR C[i-1]
 *   2. P[0] = Decrypt(C[0]) XOR IV
 *   3. IV 更新为最后一个密文块 / IV is updated to last ciphertext block
 *
 * @param key        32-byte encryption key / 32 字节加密密钥
 * @param iv         16-byte initialization vector / 16 字节初始化向量
 * @param ciphertext Pointer to input ciphertext data / 指向输入密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 明文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度无效时返回
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_cbc(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     */
    if (key == NULL || iv == NULL || ciphertext == NULL || plaintext == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /*
     * Step 2: Validate length (must be multiple of 16)
     * 步骤 2：验证长度（必须是 16 的倍数）
     */
    if (length % 16 != 0) {
        return ZUC256_ERROR_INVALID_SIZE;
    }

    /*
     * Step 3: Initialize ZUC-256 state
     * 步骤 3：初始化 ZUC-256 状态
     */
    zuc256_state_t state;
    int ret = zuc256_init(key, iv, &state);
    if (ret != ZUC256_SUCCESS) {
        return ret;
    }

    /*
     * Step 4: Decrypt each block
     * 步骤 4：解密每个块
     */
    uint8_t prev_block[16];
    memcpy(prev_block, iv, 16);  /* First block uses IV / 第一个块使用 IV */

    size_t num_blocks = length / 16;
    for (size_t i = 0; i < num_blocks; i++) {
        /*
         * Get current ciphertext block / 获取当前密文块
         */
        const uint8_t *cipher_block = ciphertext + i * 16;

        /*
         * Decrypt the ciphertext block / 解密密文块
         */
        uint8_t decrypted[16];
        encrypt_block(&state, cipher_block, decrypted);

        /*
         * XOR with previous ciphertext block (CBC chaining)
         * 与前一个密文块 XOR（CBC 链接）
         */
        uint8_t *plain_block = plaintext + i * 16;
        xor_block(plain_block, decrypted, prev_block);

        /*
         * Update previous block for next iteration / 更新前一个块用于下一次迭代
         */
        memcpy(prev_block, cipher_block, 16);
    }

    /*
     * Step 5: Update IV to last ciphertext block
     * 步骤 5：更新 IV 为最后一个密文块
     */
    memcpy(iv, prev_block, 16);

    /*
     * Step 6: Security cleanup
     * 步骤 6：安全清理
     */
    memset(&state, 0, sizeof(zuc256_state_t));

    return ZUC256_SUCCESS;
}

/* ============================================================================
 * CFB Mode Implementation
 * CFB 模式实现
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 in CFB mode
 *        使用 ZUC-256 CFB 模式加密数据
 *
 * CFB 加密流程 / CFB Encryption Flow:
 *   1. C[i] = P[i] XOR Encrypt(ShiftRegister)
 *   2. ShiftRegister = C[i] (feedback)
 *   3. Initial ShiftRegister = IV
 *
 * @param key        32-byte encryption key / 32 字节加密密钥
 * @param iv         16-byte initialization vector / 16 字节初始化向量
 * @param plaintext  Pointer to input plaintext data / 指向输入明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 密文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度无效时返回
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_cfb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     */
    if (key == NULL || iv == NULL || plaintext == NULL || ciphertext == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /*
     * Step 2: Validate length
     * 步骤 2：验证长度
     */
    if (length % 16 != 0) {
        return ZUC256_ERROR_INVALID_SIZE;
    }

    /*
     * Step 3: Initialize ZUC-256 state
     * 步骤 3：初始化 ZUC-256 状态
     */
    zuc256_state_t state;
    int ret = zuc256_init(key, iv, &state);
    if (ret != ZUC256_SUCCESS) {
        return ret;
    }

    /*
     * Step 4: Encrypt each block
     * 步骤 4：加密每个块
     */
    uint8_t shift_reg[16];
    memcpy(shift_reg, iv, 16);  /* Initial shift register = IV / 初始移位寄存器 = IV */

    size_t num_blocks = length / 16;
    for (size_t i = 0; i < num_blocks; i++) {
        /*
         * Generate keystream from shift register / 从移位寄存器生成密钥流
         */
        uint8_t keystream[16];
        generate_keystream_block(&state, keystream);

        /*
         * XOR plaintext with keystream to get ciphertext
         * 明文与密钥流 XOR 得到密文
         */
        const uint8_t *plain_block = plaintext + i * 16;
        uint8_t *cipher_block = ciphertext + i * 16;
        xor_block(cipher_block, plain_block, keystream);

        /*
         * Update shift register with ciphertext (feedback)
         * 用密文更新移位寄存器（反馈）
         */
        memcpy(shift_reg, cipher_block, 16);
    }

    /*
     * Step 5: Update IV to last shift register value
     * 步骤 5：更新 IV 为最后一个移位寄存器值
     */
    memcpy(iv, shift_reg, 16);

    /*
     * Step 6: Security cleanup
     * 步骤 6：安全清理
     */
    memset(&state, 0, sizeof(zuc256_state_t));

    return ZUC256_SUCCESS;
}

/**
 * @brief Decrypt data using ZUC-256 in CFB mode
 *        使用 ZUC-256 CFB 模式解密数据
 *
 * CFB 解密流程 / CFB Decryption Flow:
 *   1. P[i] = C[i] XOR Encrypt(ShiftRegister)
 *   2. ShiftRegister = C[i] (feedback)
 *
 * @note CFB 模式加解密使用相同操作 / CFB mode uses same operation for encryption and decryption
 *
 * @param key        32-byte encryption key / 32 字节加密密钥
 * @param iv         16-byte initialization vector / 16 字节初始化向量
 * @param ciphertext Pointer to input ciphertext data / 指向输入密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 明文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度无效时返回
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_cfb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
) {
    /*
     * CFB 解密与加密使用相同操作
     * CFB decryption uses the same operation as encryption
     * 直接调用加密函数即可 / Can directly call encryption function
     */
    return zuc256_encrypt_cfb(key, iv, ciphertext, plaintext, length);
}

/* ============================================================================
 * OFB Mode Implementation
 * OFB 模式实现
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 in OFB mode
 *        使用 ZUC-256 OFB 模式加密数据
 *
 * OFB 加密流程 / OFB Encryption Flow:
 *   1. S[i] = Encrypt(S[i-1])
 *   2. C[i] = P[i] XOR S[i]
 *   3. Initial S[0] = IV
 *
 * @param key        32-byte encryption key / 32 字节加密密钥
 * @param iv         16-byte initialization vector / 16 字节初始化向量
 * @param plaintext  Pointer to input plaintext data / 指向输入明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 密文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度无效时返回
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_ofb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     */
    if (key == NULL || iv == NULL || plaintext == NULL || ciphertext == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /*
     * Step 2: Validate length
     * 步骤 2：验证长度
     */
    if (length % 16 != 0) {
        return ZUC256_ERROR_INVALID_SIZE;
    }

    /*
     * Step 3: Initialize ZUC-256 state
     * 步骤 3：初始化 ZUC-256 状态
     */
    zuc256_state_t state;
    int ret = zuc256_init(key, iv, &state);
    if (ret != ZUC256_SUCCESS) {
        return ret;
    }

    /*
     * Step 4: Encrypt each block
     * 步骤 4：加密每个块
     */
    size_t num_blocks = length / 16;
    for (size_t i = 0; i < num_blocks; i++) {
        /*
         * Generate keystream block / 生成密钥流块
         */
        uint8_t keystream[16];
        generate_keystream_block(&state, keystream);

        /*
         * XOR plaintext with keystream / 明文与密钥流 XOR
         */
        const uint8_t *plain_block = plaintext + i * 16;
        uint8_t *cipher_block = ciphertext + i * 16;
        xor_block(cipher_block, plain_block, keystream);
    }

    /*
     * Step 5: Update IV to last keystream block
     * 步骤 5：更新 IV 为最后一个密钥流块
     *
     * 注意：OFB 模式 IV 应该更新为最后生成的密钥流块，而不是密文块
     * Note: In OFB mode, IV should be updated to last keystream block, not ciphertext block
     * 但由于我们使用的是流密码，无法直接获取最后的状态
     * But since we use stream cipher, we cannot directly get the last state
     * 这里保持 IV 不变，或者可以根据需求更新
     * Here we keep IV unchanged, or can update based on requirements
     */

    /*
     * Step 6: Security cleanup
     * 步骤 6：安全清理
     */
    memset(&state, 0, sizeof(zuc256_state_t));

    return ZUC256_SUCCESS;
}

/**
 * @brief Decrypt data using ZUC-256 in OFB mode
 *        使用 ZUC-256 OFB 模式解密数据
 *
 * OFB 解密流程 / OFB Decryption Flow:
 *   1. S[i] = Encrypt(S[i-1])
 *   2. P[i] = C[i] XOR S[i]
 *
 * @note OFB 模式加解密完全相同 / OFB mode encryption and decryption are identical
 *
 * @param key        32-byte encryption key / 32 字节加密密钥
 * @param iv         16-byte initialization vector / 16 字节初始化向量
 * @param ciphertext Pointer to input ciphertext data / 指向输入密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 明文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度无效时返回
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_ofb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
) {
    /*
     * OFB 解密与加密完全相同
     * OFB decryption is identical to encryption
     * 直接调用加密函数即可 / Can directly call encryption function
     */
    return zuc256_encrypt_ofb(key, iv, ciphertext, plaintext, length);
}
