/**
 * @file zuc256_mac.c
 * @brief ZUC-256 MAC (Message Authentication Code) 实现
 *
 * 基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》实现
 * 支持 32/64/128-bit 标签长度的 MAC 生成
 */

#include "zuc256_mac.h"
#include "zuc256_core.h"
#include <string.h>
#include <stdlib.h>

/**
 * @brief 从密钥流位流中提取指定范围的位
 *
 * @param ks       密钥流字节数组
 * @param start    起始位位置（从0开始）
 * @param len      要提取的位数
 * @param out      输出缓冲区（至少 ceil(len/8) 字节）
 *
 * @note 输出是大端序：最高位在 out[0] 的最高位
 */
static void extract_bits(const uint8_t *ks, size_t start, size_t len, uint8_t *out)
{
    size_t i;
    size_t out_bytes = (len + 7) / 8;

    /* 清除输出缓冲区 */
    memset(out, 0, out_bytes);

    /* 直接在输出缓冲区中设置位 */
    for (i = 0; i < len; i++) {
        size_t bit_pos = start + i;
        size_t src_byte = bit_pos / 8;
        size_t src_bit = 7 - (bit_pos % 8);  /* 密钥流是大端序 */

        size_t dst_byte = i / 8;
        size_t dst_bit = 7 - (i % 8);  /* 输出是大端序 */

        if (ks[src_byte] & (1 << src_bit)) {
            out[dst_byte] |= (1 << dst_bit);
        }
    }
}

/**
 * @brief 将两个位数组进行异或（按位）
 *
 * @param a        第一个数组（输入输出）
 * @param b        第二个数组
 * @param len      位数
 */
static void xor_bits(uint8_t *a, const uint8_t *b, size_t len)
{
    size_t i;
    size_t bytes = (len + 7) / 8;

    for (i = 0; i < bytes; i++) {
        a[i] ^= b[i];
    }
}

/**
 * @brief 生成 MAC 标签
 */
int zuc256_mac(const uint8_t *key, const uint8_t *iv,
               const uint8_t *msg, size_t msg_bitlen,
               uint8_t *tag, size_t tag_bits)
{
    const uint8_t *d;
    size_t tag_bytes;
    size_t L;  /* 需要生成的密钥流字数 */
    size_t ks_bytes;
    uint8_t *keystream;
    uint8_t tag_buf[16] = {0};
    size_t i;
    zuc256_ctx ctx;

    /* 参数验证 */
    if (!key || !iv || !msg || !tag)
        return -1;

    if (tag_bits != 32 && tag_bits != 64 && tag_bits != 128)
        return -1;

    /* 根据标签长度选择 di 常量 */
    if (tag_bits == 32) {
        d = D_32;
    } else if (tag_bits == 64) {
        d = D_64;
    } else {  /* 128 */
        d = D_128;
    }

    /* 计算 L = ceil(msg_bitlen/32) + 2*tag_bits/32 */
    tag_bytes = (tag_bits + 7) / 8;  /* 标签字节数：32→4, 64→8, 128→16 */
    L = (msg_bitlen + 31) / 32 + 2 * tag_bytes / 4;
    ks_bytes = L * 4;  /* 密钥流字节数 */

    /* 分配密钥流缓冲区 */
    keystream = (uint8_t *)malloc(ks_bytes);
    if (!keystream)
        return -1;

    /* 初始化 ZUC-256 */
    if (zuc256_init(&ctx, key, iv, d) != 0) {
        free(keystream);
        return -1;
    }

    /* 生成 L 个密钥流字 */
    if (zuc256_generate_keystream(&ctx, keystream, ks_bytes) != 0) {
        zuc256_clear(&ctx);
        free(keystream);
        return -1;
    }

    /* 初始化 Tag = 密钥流的前 tag_bits 位 */
    extract_bits(keystream, 0, tag_bits, tag_buf);

    /* 对消息的每一位进行处理
     * for i = 0 to bitlen-1:
     *     if msg[i] == 1:
     *         Tag ^= W_i
     * W_i = 密钥流[tag_bits+i : tag_bits+i+tag_bits-1]
     */
    for (i = 0; i < msg_bitlen; i++) {
        size_t msg_byte = i / 8;
        size_t msg_bit = 7 - (i % 8);  /* 大端序：最高位在前 */

        /* 跳过无效位（当消息长度不是8的倍数时） */
        if (msg_byte >= (msg_bitlen + 7) / 8)
            break;

        if (msg[msg_byte] & (1 << msg_bit)) {
            /* 提取 W_i 并与 Tag 异或 */
            uint8_t wi[16] = {0};
            extract_bits(keystream, tag_bits + i, tag_bits, wi);
            xor_bits(tag_buf, wi, tag_bits);
        }
    }

    /* Tag ^= W_l
     * W_l = 密钥流[tag_bits+bitlen : tag_bits+bitlen+tag_bits-1]
     */
    {
        uint8_t wl[16] = {0};
        extract_bits(keystream, tag_bits + msg_bitlen, tag_bits, wl);
        xor_bits(tag_buf, wl, tag_bits);
    }

    /* 输出 Tag */
    memcpy(tag, tag_buf, tag_bytes);

    zuc256_clear(&ctx);
    free(keystream);
    return 0;
}
