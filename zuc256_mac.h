/**
 * @file zuc256_mac.h
 * @brief ZUC-256 MAC (Message Authentication Code) 接口
 *
 * 基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》实现
 * 支持 32/64/128-bit 标签长度的 MAC 生成
 *
 * @note 标签长度相关常量：
 *       - 32-bit 标签: d2 LSB=0
 *       - 64-bit 标签: d0 LSB=1
 *       - 128-bit 标签: d0 LSB=1, d2 LSB=0
 */

#ifndef ZUC256_MAC_H
#define ZUC256_MAC_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 生成 MAC 标签
 *
 * 使用 ZUC-256 算法计算消息认证码（一次性接口）
 *
 * 算法流程：
 * 1. 根据 tag_bits 选择 di 数组
 * 2. 计算 L = ceil(msg_bitlen/32) + 2*tag_bits/32
 * 3. 生成 L 个 32-bit 密钥流字
 * 4. 初始化 Tag = 密钥流的前 tag_bits 位
 * 5. 对消息的每一位：若为 1，则 Tag ^= W_i
 * 6. Tag ^= W_l（最后再异或一次）
 *
 * @param key        256-bit 密钥（32字节）
 * @param iv         128-bit 初始化向量（16字节）
 * @param msg        消息数据
 * @param msg_bitlen 消息长度（位）
 * @param tag        输出标签缓冲区
 * @param tag_bits   标签长度（32、64 或 128）
 * @return           0 表示成功，-1 表示参数错误
 */
int zuc256_mac(const uint8_t key[32], const uint8_t iv[16],
               const uint8_t *msg, size_t msg_bitlen,
               uint8_t *tag, size_t tag_bits);

/**
 * @brief 32-bit MAC 标签用 di 常量
 *
 * d2 的 LSB 设为 0（原始 d2=0x7B → 0x7A）
 */
static const uint8_t D_32[16] = {
    0x64, 0x43, 0x7A, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/**
 * @brief 64-bit MAC 标签用 di 常量
 *
 * d0 的 LSB 设为 1（原始 d0=0x64 → 0x65）
 */
static const uint8_t D_64[16] = {
    0x65, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/**
 * @brief 128-bit MAC 标签用 di 常量
 *
 * d0 LSB=1 且 d2 LSB=0（d0=0x65, d2=0x7A）
 */
static const uint8_t D_128[16] = {
    0x65, 0x43, 0x7A, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_MAC_H */
