/**
 * @file zuc256_modes.h
 * @brief ZUC-256 分组模式接口
 *
 * 基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》实现
 * 支持 CBC/CFB/OFB 分组模式
 *
 * @note 所有模式使用 128-bit (16字节) 块大小，与 5G/3GPP 标准对齐
 * @note len 必须是 16 的倍数，调用方负责填充
 */

#ifndef ZUC256_MODES_H
#define ZUC256_MODES_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief CBC 模式加密
 *
 * @param key  256-bit 密钥（32字节）
 * @param iv   初始化向量（16字节）
 * @param in   输入数据
 * @param out  输出缓冲区（与输入长度相同）
 * @param len  数据长度（必须是 16 的倍数）
 * @return     0 表示成功，-1 表示参数错误
 */
int zuc256_encrypt_cbc(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);

/**
 * @brief CBC 模式解密
 *
 * @param key  256-bit 密钥（32字节）
 * @param iv   初始化向量（16字节）
 * @param in   输入数据
 * @param out  输出缓冲区（与输入长度相同）
 * @param len  数据长度（必须是 16 的倍数）
 * @return     0 表示成功，-1 表示参数错误
 */
int zuc256_decrypt_cbc(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);

/**
 * @brief CFB 模式加密
 *
 * @param key  256-bit 密钥（32字节）
 * @param iv   初始化向量（16字节）
 * @param in   输入数据
 * @param out  输出缓冲区（与输入长度相同）
 * @param len  数据长度（必须是 16 的倍数）
 * @return     0 表示成功，-1 表示参数错误
 */
int zuc256_encrypt_cfb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);

/**
 * @brief CFB 模式解密
 *
 * @param key  256-bit 密钥（32字节）
 * @param iv   初始化向量（16字节）
 * @param in   输入数据
 * @param out  输出缓冲区（与输入长度相同）
 * @param len  数据长度（必须是 16 的倍数）
 * @return     0 表示成功，-1 表示参数错误
 */
int zuc256_decrypt_cfb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);

/**
 * @brief OFB 模式加密
 *
 * @param key  256-bit 密钥（32字节）
 * @param iv   初始化向量（16字节）
 * @param in   输入数据
 * @param out  输出缓冲区（与输入长度相同）
 * @param len  数据长度（必须是 16 的倍数）
 * @return     0 表示成功，-1 表示参数错误
 */
int zuc256_encrypt_ofb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);

/**
 * @brief OFB 模式解密
 *
 * OFB 模式加密和解密操作相同
 */
#define zuc256_decrypt_ofb zuc256_encrypt_ofb

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_MODES_H */
