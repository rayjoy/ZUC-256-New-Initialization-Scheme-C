/**
 * @file zuc256_core.h
 * @brief ZUC-256 流密码核心算法接口
 *
 * 基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》实现
 * 支持 256-bit 密钥和 128-bit IV，48轮初始化
 */

#ifndef ZUC256_CORE_H
#define ZUC256_CORE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief ZUC-256 上下文结构体
 *
 * 包含 LFSR 状态（16个31-bit单元）、FSM记忆单元和初始化标记
 */
typedef struct {
    uint32_t lfsr[16];      /**< 16个31-bit LFSR单元，存储在uint32_t的低31位 */
    uint32_t r1;            /**< FSM记忆单元1 */
    uint32_t r2;            /**< FSM记忆单元2 */
    uint8_t  initialized;   /**< 初始化完成标记 */
} zuc256_ctx;

/**
 * @brief 初始化 ZUC-256 上下文
 *
 * 执行48轮初始化，使用指定的密钥、IV和常量di
 *
 * @param ctx    上下文指针
 * @param key    256-bit密钥（32字节）
 * @param iv     128-bit初始化向量（16字节）
 * @param d      16个7-bit常量di（16字节数组，每个元素低7位有效）
 * @return       0表示成功，-1表示参数错误
 */
int zuc256_init(zuc256_ctx *ctx, const uint8_t key[32],
                const uint8_t iv[16], const uint8_t d[16]);

/**
 * @brief 生成密钥流
 *
 * 连续生成指定长度的密钥流字节
 *
 * @param ctx      已初始化的上下文
 * @param out      输出缓冲区
 * @param out_len  需要生成的字节数
 * @return         0表示成功，-1表示参数错误
 */
int zuc256_generate_keystream(zuc256_ctx *ctx, uint8_t *out, size_t out_len);

/**
 * @brief 安全清零上下文
 *
 * 清除所有敏感数据（密钥、内部状态）
 *
 * @param ctx  上下文指针
 */
void zuc256_clear(zuc256_ctx *ctx);

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_CORE_H */
