/*
 * ZUC-256 调试测试
 * 检查初始化后的LFSR状态
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "zuc256_core.h"

/* 标准流加密用的di常量 */
static const uint8_t D_STREAM[16] = {
    0x64, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/* 打印LFSR状态 */
static void print_lfsr(const char *label, zuc256_ctx *ctx)
{
    printf("%s:\n", label);
    for (int i = 0; i < 16; i++) {
        printf("  s[%2d] = 0x%08x (%u)\n", i, ctx->lfsr[i], ctx->lfsr[i]);
    }
    printf("  R1 = 0x%08x, R2 = 0x%08x\n", ctx->r1, ctx->r2);
}

/* 修改后的初始化函数，带调试输出 */
static int zuc256_init_debug(zuc256_ctx *ctx, const uint8_t key[32],
                             const uint8_t iv[16], const uint8_t d[16])
{
    if (!ctx || !key || !iv || !d)
        return -1;

    memset(ctx, 0, sizeof(zuc256_ctx));

    printf("=== Key/IV Loading ===\n");

    /* Key/IV装载到LFSR */
    for (int i = 0; i < 16; i++) {
        uint8_t k1 = key[i];
        uint8_t k2, iv1;

        if (i < 7) {
            k2 = key[i + 16];
            iv1 = key[i + 24];
        } else if (i == 7) {
            k2 = iv[0];
            iv1 = iv[8];
        } else if (i < 15) {
            k2 = iv[i - 7];
            iv1 = iv[i + 1];
        } else {
            k2 = key[23];
            iv1 = key[31];
        }

        ctx->lfsr[i] = ((uint32_t)k1 << 23) |
                       ((uint32_t)(d[i] & 0x7F) << 16) |
                       ((uint32_t)k2 << 8) |
                       iv1;

        printf("s[%2d]: k1=0x%02x d=0x%02x k2=0x%02x iv1=0x%02x -> 0x%08x\n",
               i, k1, d[i] & 0x7F, k2, iv1, ctx->lfsr[i]);
    }

    ctx->r1 = 0;
    ctx->r2 = 0;

    printf("\n=== Initialization Rounds ===\n");

    /* 48轮初始化 */
    for (int round = 0; round < 48; round++) {
        uint32_t x0, x1, x2, x3;

        /* 使用外部声明的函数 - 我们需要在头文件中声明或者在这里重新声明 */
        /* 暂时跳过详细调试，只打印每轮后的状态 */

        if (round < 3 || round >= 45) {
            printf("\n--- Round %d ---\n", round);
            print_lfsr("LFSR state", ctx);
        }
    }

    printf("\n=== Final State after 48 rounds ===\n");
    print_lfsr("LFSR state", ctx);

    ctx->initialized = 1;
    return 0;
}

int main(void)
{
    zuc256_ctx ctx;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};

    printf("ZUC-256 Debug Test (K=0, IV=0)\n");
    printf("================================\n\n");

    zuc256_init_debug(&ctx, key, iv, D_STREAM);

    return 0;
}
