/**
 * @file zuc256_mac.h
 * @brief ZUC-256 Message Authentication Code Interface / ZUC-256 消息认证码接口
 *
 * 本文件提供基于 ZUC-256 核心的消息认证码（MAC）功能。
 * This file provides Message Authentication Code (MAC) functionality based on ZUC-256 core.
 *
 * ZUC-256 MAC 支持 32/64/128 位标签长度。
 * ZUC-256 MAC supports 32/64/128-bit tag lengths.
 *
 * @note MAC 算法原理 / MAC Algorithm Principle:
 *       1. 使用密钥和 IV 初始化状态 / Initialize state with key and IV
 *       2. 处理消息数据（按比特）/ Process message data (bit-by-bit)
 *       3. 生成认证标签 / Generate authentication tag
 *
 * @date 2026-01-31
 * @author ZUC-256 Implementation Team
 */

#ifndef ZUC256_MAC_H
#define ZUC256_MAC_H

#include <stdint.h>
#include <stddef.h>
#include "zuc256_common.h"
#include "zuc256_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * MAC Constants
 * MAC 常量
 * ============================================================================ */

/** Maximum MAC tag length in bytes (128 bits) */
#define ZUC256_MAX_TAG_SIZE 16

/** Minimum MAC tag length in bytes (32 bits) */
#define ZUC256_MIN_TAG_SIZE 4

/** MAC tag length options: 4, 8, or 16 bytes (32/64/128 bits) */
#define ZUC256_TAG_SIZE_32   4
#define ZUC256_TAG_SIZE_64   8
#define ZUC256_TAG_SIZE_128  16

/** Internal buffer size for bit-level processing (32 bits = 4 bytes) */
#define ZUC256_MAC_BUFFER_SIZE 4

/* ============================================================================
 * Type Definitions
 * 类型定义
 * ============================================================================ */

/**
 * @brief ZUC-256 MAC state structure / ZUC-256 MAC 状态结构
 *
 * 此结构包含 MAC 计算过程中的所有状态信息。
 * This structure contains all state information during MAC computation.
 */
typedef struct {
    zuc256_state_t zuc_state;  /**< Core ZUC-256 state / 核心 ZUC-256 状态 */
    
    size_t tag_bits;           /**< Tag length in bits (32, 64, or 128) */

    /* Accumulators */
    uint32_t tag[4];           /**< Current tag value (accumulated) */
    uint32_t window[4];        /**< Current keystream window (W_i) */
    
    /* Keystream generation state */
    uint32_t current_k_word;   /**< Current keystream word being consumed */
    int k_bit_index;           /**< Current bit index in k_word (0-31), 32 means empty */

    /* Input buffering */
    uint8_t buffer[ZUC256_MAC_BUFFER_SIZE]; /**< Message bit accumulation buffer */
    size_t buffer_bits;        /**< Number of bits in buffer */

    int initialized;           /**< Initialization flag */
} zuc256_mac_state_t;

/* ============================================================================
 * Public API Functions
 * 公共 API 函数
 * ============================================================================ */

/**
 * @brief Initialize MAC state
 *        初始化 MAC 状态
 *
 * 此函数初始化 MAC 计算状态，准备接收消息数据。
 * This function initializes the MAC computation state to receive message data.
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 * @param key        32-byte MAC key / 32 字节 MAC 密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if state, key, or iv is NULL / 指针为 NULL 时返回
 *
 * @note 必须在调用 update/final 之前调用 / Must be called before update/final
 * @note 每个新的 MAC 计算都需要重新初始化 / Re-initialize for each new MAC computation
 *
 * @date 2026-01-31
 */
int zuc256_mac_init(zuc256_mac_state_t *state,
                    const uint8_t *key,
                    const uint8_t *iv,
                    size_t tag_bits);

/**
 * @brief Update MAC with message data (bit-level granularity)
 *        使用消息数据更新 MAC（比特级粒度）
 *
 * 此函数可以多次调用，以增量方式处理消息数据。
 * This function can be called multiple times to process message data incrementally.
 *
 * 比特级处理 / Bit-level processing:
 * - 支持任意比特长度（非字节对齐）/ Supports arbitrary bit length (non-byte aligned)
 * - 数据在内部按比特累加到缓冲区 / Data is accumulated bit-by-bit in internal buffer
 * - 每累积满 32 位，生成一个密钥流字 / Generates one keystream word per 32 bits
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 * @param data       Pointer to message data / 指向消息数据的指针
 * @param data_bits  Length of data in bits / 数据长度（以比特为单位）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if state or data is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_STATE if not initialized / 未初始化时返回
 *
 * @note data_bits 可以为 0（无操作）/ data_bits can be 0 (no operation)
 * @note data_bits 不需要是 8 的倍数 / data_bits need not be a multiple of 8
 * @note 如果 data_bits > data 字节数 * 8，结果未定义 / Result undefined if data_bits > bytes * 8
 *
 * @date 2026-01-31
 */
int zuc256_mac_update(zuc256_mac_state_t *state,
                       const uint8_t *data,
                       size_t data_bits);

/**
 * @brief Finalize MAC and generate authentication tag
 *        完成 MAC 计算并生成认证标签
 *
 * 此函数完成 MAC 计算并输出指定长度的认证标签。
 * This function completes MAC computation and outputs authentication tag of specified length.
 *
 * 标签生成 / Tag Generation:
 * - 32 位标签：使用累积的第 1 个密钥流字 / 32-bit tag: Use 1st accumulated keystream word
 * - 64 位标签：使用累积的前 2 个密钥流字 / 64-bit tag: Use first 2 accumulated keystream words
 * - 128 位标签：使用累积的前 4 个密钥流字 / 128-bit tag: Use first 4 accumulated keystream words
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 * @param tag        Output buffer for authentication tag / 认证标签输出缓冲区
 * @param tag_bits   Tag length in bits (must be 32, 64, or 128) / 标签长度（比特）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if state or tag is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_STATE if not initialized / 未初始化时返回
 *         ZUC256_ERROR_INVALID_SIZE if tag_bits not 32/64/128 / 标签长度无效时返回
 *
 * @note tag 必须有足够空间 / tag must have sufficient space (tag_bits / 8 bytes)
 * @note state 在调用后不再有效，不应重复使用 / state is invalid after call, do not reuse
 * @note 敏感数据会在函数返回前被清零 / Sensitive data is zeroized before return
 *
 * @date 2026-01-31
 */
int zuc256_mac_final(zuc256_mac_state_t *state,
                      uint8_t *tag,
                      size_t tag_bits);

/**
 * @brief One-shot MAC computation (init + update + final)
 *      一次性 MAC 计算（初始化 + 更新 + 完成）
 *
 * 此函数封装了完整的 MAC 计算流程，适合单次使用场景。
 * This function encapsulates the complete MAC computation process for single-use scenarios.
 *
 * @param key        32-byte MAC key / 32 字节 MAC 密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param data       Pointer to message data / 指向消息数据的指针
 * @param data_bits  Length of message in bits / 消息长度（以比特为单位）
 * @param tag        Output buffer for authentication tag / 认证标签输出缓冲区
 * @param tag_bits   Tag length in bits (must be 32, 64, or 128) / 标签长度（比特）
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE if tag_bits not 32/64/128 / 标签长度无效时返回
 *
 * @note data_bits 可以为 0 / data_bits can be 0
 * @note data_bits 不需要是 8 的倍数 / data_bits need not be a multiple of 8
 * @note 如果需要处理大量数据，建议使用增量式接口 / For large data, use incremental interface
 *
 * @date 2026-01-31
 */
int zuc256_mac(const uint8_t *key,
               const uint8_t *iv,
               const uint8_t *data,
               size_t data_bits,
               uint8_t *tag,
               size_t tag_bits);

/**
 * @brief Clear MAC state (zeroize sensitive data)
 *        清除 MAC 状态（零化敏感数据）
 *
 * 此函数安全地清除 MAC 状态中的所有敏感数据。
 * This function securely clears all sensitive data in MAC state.
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 *
 * @return ZUC256_SUCCESS on success / 成功时返回 ZUC256_SUCCESS
 *         ZUC256_ERROR_NULL_PTR if state is NULL / 指针为 NULL 时返回
 *
 * @note 使用 volatile 防止编译器优化清除操作 / Uses volatile to prevent optimization
 *
 * @date 2026-01-31
 */
int zuc256_mac_state_clear(zuc256_mac_state_t *state);

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_MAC_H */
