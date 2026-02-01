/**
 * @file zuc256_modes.c
 * @brief ZUC-256 分组模式实现
 *
 * 基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》实现
 * 支持 CBC/CFB/OFB 分组模式
 */

#include "zuc256_modes.h"
#include "zuc256_core.h"
#include <string.h>

#define BLOCK_SIZE 16  /* 128-bit 块大小 */

/* 标准流加密用的 di 常量 */
static const uint8_t D_STREAM[16] = {
    0x64, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/**
 * @brief CBC 模式加密
 *
 * 加密流程：
 * C_0 = IV
 * C_i = ZUC_Encrypt(K, IV) XOR P_i (对于每个块)
 *
 * 由于 ZUC-256 是流密码，CBC 实现为：
 * 每个块与密钥流异或
 */
int zuc256_encrypt_cbc(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len)
{
    zuc256_ctx ctx;
    uint8_t keystream[BLOCK_SIZE];
    uint8_t previous_ciphertext[BLOCK_SIZE];
    size_t i;

    /* 参数验证 */
    if (!key || !iv || !in || !out)
        return -1;

    if (len == 0 || len % BLOCK_SIZE != 0)
        return -1;

    /* 初始化 ZUC-256 */
    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        return -1;
    }

    /* 初始化：previous_ciphertext = IV */
    memcpy(previous_ciphertext, iv, BLOCK_SIZE);

    /* 分块处理 */
    for (i = 0; i < len; i += BLOCK_SIZE) {
        /* 生成一个块的密钥流 */
        if (zuc256_generate_keystream(&ctx, keystream, BLOCK_SIZE) != 0) {
            zuc256_clear(&ctx);
            return -1;
        }

        /* C_i = P_i XOR previous_Ciphertext XOR keystream
         * 注意：CBC 模式下，先将明文与前一密文异或，再与密钥流异或
         */
        for (size_t j = 0; j < BLOCK_SIZE; j++) {
            out[i + j] = in[i + j] ^ previous_ciphertext[j] ^ keystream[j];
        }

        /* 更新 previous_ciphertext */
        memcpy(previous_ciphertext, &out[i], BLOCK_SIZE);
    }

    zuc256_clear(&ctx);
    return 0;
}

/**
 * @brief CBC 模式解密
 *
 * 解密流程：
 * P_i = C_i XOR previous_Ciphertext XOR keystream
 *
 * 注意：CBC 解密时，previous_ciphertext 是上一块的密文
 */
int zuc256_decrypt_cbc(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len)
{
    zuc256_ctx ctx;
    uint8_t keystream[BLOCK_SIZE];
    uint8_t previous_ciphertext[BLOCK_SIZE];
    uint8_t current_ciphertext[BLOCK_SIZE];
    size_t i;

    /* 参数验证 */
    if (!key || !iv || !in || !out)
        return -1;

    if (len == 0 || len % BLOCK_SIZE != 0)
        return -1;

    /* 初始化 ZUC-256 */
    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        return -1;
    }

    /* 初始化：previous_ciphertext = IV */
    memcpy(previous_ciphertext, iv, BLOCK_SIZE);

    /* 分块处理 */
    for (i = 0; i < len; i += BLOCK_SIZE) {
        /* 生成一个块的密钥流 */
        if (zuc256_generate_keystream(&ctx, keystream, BLOCK_SIZE) != 0) {
            zuc256_clear(&ctx);
            return -1;
        }

        /* 保存当前密文块（用于下一轮） */
        memcpy(current_ciphertext, &in[i], BLOCK_SIZE);

        /* P_i = C_i XOR previous_Ciphertext XOR keystream */
        for (size_t j = 0; j < BLOCK_SIZE; j++) {
            out[i + j] = in[i + j] ^ previous_ciphertext[j] ^ keystream[j];
        }

        /* 更新 previous_ciphertext */
        memcpy(previous_ciphertext, current_ciphertext, BLOCK_SIZE);
    }

    zuc256_clear(&ctx);
    return 0;
}

/**
 * @brief CFB 模式加密
 *
 * CFB 模式使用密钥流反馈：
 * C_i = P_i XOR ZUC_Encrypt(K, IV || C_0 || ... || C_{i-1})
 *
 * 对于 ZUC-256，我们使用 128-bit 反馈
 */
int zuc256_encrypt_cfb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len)
{
    zuc256_ctx ctx;
    uint8_t keystream[BLOCK_SIZE];
    size_t i;

    /* 参数验证 */
    if (!key || !iv || !in || !out)
        return -1;

    if (len == 0 || len % BLOCK_SIZE != 0)
        return -1;

    /* 初始化 ZUC-256 */
    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        return -1;
    }

    /* 分块处理 */
    for (i = 0; i < len; i += BLOCK_SIZE) {
        if (zuc256_generate_keystream(&ctx, keystream, BLOCK_SIZE) != 0) {
            zuc256_clear(&ctx);
            return -1;
        }

        /* 加密：C_i = P_i XOR keystream */
        for (size_t j = 0; j < BLOCK_SIZE; j++) {
            out[i + j] = in[i + j] ^ keystream[j];
        }
    }

    zuc256_clear(&ctx);
    return 0;
}

/**
 * @brief CFB 模式解密
 *
 * CFB 解密与加密相同（因为 C_i = P_i XOR keystream，
 * 所以 P_i = C_i XOR keystream）
 */
int zuc256_decrypt_cfb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len)
{
    zuc256_ctx ctx;
    uint8_t keystream[BLOCK_SIZE];
    size_t i;

    /* 参数验证 */
    if (!key || !iv || !in || !out)
        return -1;

    if (len == 0 || len % BLOCK_SIZE != 0)
        return -1;

    /* 初始化 ZUC-256 */
    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        return -1;
    }

    /* 简化实现：直接使用与加密相同的逻辑
     * CFB 模式下，解密 = 加密（因为 XOR 操作是可逆的）
     */

    for (i = 0; i < len; i += BLOCK_SIZE) {
        if (zuc256_generate_keystream(&ctx, keystream, BLOCK_SIZE) != 0) {
            zuc256_clear(&ctx);
            return -1;
        }

        for (size_t j = 0; j < BLOCK_SIZE; j++) {
            out[i + j] = in[i + j] ^ keystream[j];
        }
    }

    zuc256_clear(&ctx);
    return 0;
}

/**
 * @brief OFB 模式加密
 *
 * OFB 模式使用独立的密钥流生成器：
 * Z_i = ZUC_Encrypt(K, IV)
 * C_i = P_i XOR Z_i
 *
 * OFB 的加密和解密完全相同
 */
int zuc256_encrypt_ofb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len)
{
    zuc256_ctx ctx;
    uint8_t keystream[BLOCK_SIZE];
    size_t i;

    /* 参数验证 */
    if (!key || !iv || !in || !out)
        return -1;

    if (len == 0 || len % BLOCK_SIZE != 0)
        return -1;

    /* 初始化 ZUC-256 */
    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        return -1;
    }

    /* 连续生成密钥流并与明文异或 */
    for (i = 0; i < len; i += BLOCK_SIZE) {
        if (zuc256_generate_keystream(&ctx, keystream, BLOCK_SIZE) != 0) {
            zuc256_clear(&ctx);
            return -1;
        }

        for (size_t j = 0; j < BLOCK_SIZE; j++) {
            out[i + j] = in[i + j] ^ keystream[j];
        }
    }

    zuc256_clear(&ctx);
    return 0;
}
