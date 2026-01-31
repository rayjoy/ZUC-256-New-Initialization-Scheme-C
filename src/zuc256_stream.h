/**
 * @file zuc256_stream.h
 * @brief ZUC-256 Stream Encryption Interface / ZUC-256 流式加密接口
 *
 * 本文件提供基于 ZUC-256 核心的流式加密和解密接口。
 * This file provides stream encryption and decryption interfaces based on ZUC-256 core.
 *
 * @note 流式加密原理 / Stream Cipher Principle:
 *       密文 = 明文 XOR 密钥流 / Ciphertext = Plaintext XOR Keystream
 *       明文 = 密文 XOR 密钥流 / Plaintext = Ciphertext XOR Keystream
 *       加密和解密使用相同操作 / Encryption and decryption use the same operation
 *
 * @date 2026-01-31
 * @author ZUC-256 Implementation Team
 */

#ifndef ZUC256_STREAM_H
#define ZUC256_STREAM_H

#include <stdint.h>
#include <stddef.h>
#include "zuc256_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Public API Functions
 * 公共 API 函数
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 stream cipher
 *        使用 ZUC-256 流密码加密数据
 *
 * 加密过程 / Encryption Process:
 *   1. 使用 key 和 IV 初始化 ZUC-256 状态 / Initialize ZUC-256 state with key and IV
 *   2. 生成密钥流 / Generate keystream
 *   3. 明文与密钥流进行 XOR 运算 / XOR plaintext with keystream
 *   4. 安全清理状态 / Securely clear state
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param plaintext  Pointer to input plaintext data / 指向明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 密文输出缓冲区指针
 * @param length     Data length in bytes / 数据长度（以字节为单位）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_KEY_SIZE if key size is not 32 / 密钥长度不是 32 时返回
 *         ZUC256_ERROR_INVALID_IV_SIZE if IV size is not 16 / IV 长度不是 16 时返回
 *
 * @note 原地加密支持 / Supports in-place encryption:
 *       plaintext 和 ciphertext 可以指向同一地址
 *       plaintext and ciphertext can point to the same address
 *
 * @note 安全注意事项 / Security considerations:
 *       - 必须使用唯一的 IV / Must use unique IV for each encryption
 *       - 相同的 key+IV 组合不能重复使用 / Same key+IV combination must not be reused
 *       - 密钥流不能重用 / Keystream must not be reused
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_stream(
    const uint8_t *key,
    const uint8_t *iv,
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
);

/**
 * @brief Decrypt data using ZUC-256 stream cipher
 *        使用 ZUC-256 流密码解密数据
 *
 * 解密过程 / Decryption Process:
 *   由于流密码的性质，解密操作与加密完全相同。
 *   Due to the nature of stream ciphers, decryption is identical to encryption.
 *
 *   plaintext[i] = ciphertext[i] XOR keystream[i]
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param ciphertext Pointer to input ciphertext data / 指向密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 明文输出缓冲区指针
 * @param length     Data length in bytes / 数据长度（以字节为单位）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_KEY_SIZE if key size is not 32 / 密钥长度不是 32 时返回
 *         ZUC256_ERROR_INVALID_IV_SIZE if IV size is not 16 / IV 长度不是 16 时返回
 *
 * @note 原地解密支持 / Supports in-place decryption:
 *       ciphertext 和 plaintext 可以指向同一地址
 *       ciphertext and plaintext can point to the same address
 *
 * @note 实现细节 / Implementation detail:
 *       此函数内部直接调用 zuc256_encrypt_stream()
 *       This function internally calls zuc256_encrypt_stream() directly
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_stream(
    const uint8_t *key,
    const uint8_t *iv,
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
);

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_STREAM_H */
