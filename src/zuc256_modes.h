/**
 * @file zuc256_modes.h
 * @brief ZUC-256 Block Cipher Modes Interface / ZUC-256 分组密码模式接口
 *
 * 本文件提供基于 ZUC-256 流密码的分组密码模式封装。
 * This file provides block cipher mode wrappers based on ZUC-256 stream cipher.
 *
 * 支持的模式 / Supported Modes:
 *   - CBC (Cipher Block Chaining) / 密码块链接模式
 *   - CFB (Cipher Feedback) / 密码反馈模式
 *   - OFB (Output Feedback) / 输出反馈模式
 *
 * @note 这些模式基于 ZUC-256 流密码构建，而非块密码
 *       These modes are built on ZUC-256 stream cipher, not block cipher
 *
 * @date 2026-01-31
 * @author ZUC-256 Implementation Team
 */

#ifndef ZUC256_MODES_H
#define ZUC256_MODES_H

#include <stdint.h>
#include <stddef.h>
#include "zuc256_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Mode Constants
 * 模式常量
 * ============================================================================ */

/** Block size in bytes (128 bits) */
#define ZUC256_BLOCK_SIZE 16

/* ============================================================================
 * Public API Functions - CBC Mode
 * 公共 API 函数 - CBC 模式
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 in CBC mode
 *        使用 ZUC-256 CBC 模式加密数据
 *
 * CBC 加密流程 / CBC Encryption Flow:
 *   - C[i] = Encrypt(P[i] XOR C[i-1]) / C[i] = 加密(P[i] XOR C[i-1])
 *   - C[0] = Encrypt(P[0] XOR IV) / C[0] = 加密(P[0] XOR IV)
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param plaintext  Pointer to input plaintext data / 指向输入明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 密文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度（必须是 16 的倍数）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度不是 16 的倍数时返回
 *
 * @note 原地加密支持 / Supports in-place encryption
 * @note IV 会在加密后更新为最后一个密文块 / IV is updated to last ciphertext block after encryption
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_cbc(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
);

/**
 * @brief Decrypt data using ZUC-256 in CBC mode
 *        使用 ZUC-256 CBC 模式解密数据
 *
 * CBC 解密流程 / CBC Decryption Flow:
 *   - P[i] = Decrypt(C[i]) XOR C[i-1] / P[i] = 解密(C[i]) XOR C[i-1]
 *   - P[0] = Decrypt(C[0]) XOR IV / P[0] = 解密(C[0]) XOR IV
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param ciphertext Pointer to input ciphertext data / 指向输入密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 明文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度（必须是 16 的倍数）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度不是 16 的倍数时返回
 *
 * @note 原地解密支持 / Supports in-place decryption
 * @note IV 会在解密后更新为最后一个密文块 / IV is updated to last ciphertext block after decryption
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_cbc(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
);

/* ============================================================================
 * Public API Functions - CFB Mode
 * 公共 API 函数 - CFB 模式
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 in CFB mode
 *        使用 ZUC-256 CFB 模式加密数据
 *
 * CFB 加密流程 / CFB Encryption Flow:
 *   - C[i] = P[i] XOR Encrypt(ShiftRegister) / C[i] = P[i] XOR 加密(移位寄存器)
 *   - ShiftRegister is updated with C[i] / 移位寄存器用 C[i] 更新
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param plaintext  Pointer to input plaintext data / 指向输入明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 密文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度（必须是 16 的倍数）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度不是 16 的倍数时返回
 *
 * @note 原地加密支持 / Supports in-place encryption
 * @note IV 会在加密后更新 / IV is updated after encryption
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_cfb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
);

/**
 * @brief Decrypt data using ZUC-256 in CFB mode
 *        使用 ZUC-256 CFB 模式解密数据
 *
 * CFB 解密流程 / CFB Decryption Flow:
 *   - P[i] = C[i] XOR Encrypt(ShiftRegister) / P[i] = C[i] XOR 加密(移位寄存器)
 *   - ShiftRegister is updated with C[i] / 移位寄存器用 C[i] 更新
 *
 * @note CFB 模式加解密使用相同操作 / CFB mode uses same operation for encryption and decryption
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param ciphertext Pointer to input ciphertext data / 指向输入密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 明文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度（必须是 16 的倍数）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度不是 16 的倍数时返回
 *
 * @note 原地解密支持 / Supports in-place decryption
 * @note IV 会在解密后更新 / IV is updated after decryption
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_cfb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
);

/* ============================================================================
 * Public API Functions - OFB Mode
 * 公共 API 函数 - OFB 模式
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 in OFB mode
 *        使用 ZUC-256 OFB 模式加密数据
 *
 * OFB 加密流程 / OFB Encryption Flow:
 *   - S[i] = Encrypt(S[i-1]) / S[i] = 加密(S[i-1])
 *   - C[i] = P[i] XOR S[i] / C[i] = P[i] XOR S[i]
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param plaintext  Pointer to input plaintext data / 指向输入明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 密文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度（必须是 16 的倍数）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度不是 16 的倍数时返回
 *
 * @note 原地加密支持 / Supports in-place encryption
 * @note OFB 模式加解密完全相同 / OFB mode encryption and decryption are identical
 * @note IV 会在加密后更新为最后生成的密钥流块 / IV is updated to last keystream block after encryption
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_ofb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
);

/**
 * @brief Decrypt data using ZUC-256 in OFB mode
 *        使用 ZUC-256 OFB 模式解密数据
 *
 * OFB 解密流程 / OFB Decryption Flow:
 *   - S[i] = Encrypt(S[i-1]) / S[i] = 加密(S[i-1])
 *   - P[i] = C[i] XOR S[i] / P[i] = C[i] XOR S[i]
 *
 * @note OFB 模式加解密完全相同 / OFB mode encryption and decryption are identical
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param ciphertext Pointer to input ciphertext data / 指向输入密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 明文输出缓冲区指针
 * @param length     Data length in bytes (must be multiple of 16) / 数据长度（必须是 16 的倍数）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if length is not multiple of 16 / 长度不是 16 的倍数时返回
 *
 * @note 原地解密支持 / Supports in-place decryption
 * @note IV 会在解密后更新为最后生成的密钥流块 / IV is updated to last keystream block after decryption
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_ofb(
    const uint8_t *key,
    uint8_t iv[16],
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
);

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_MODES_H */
