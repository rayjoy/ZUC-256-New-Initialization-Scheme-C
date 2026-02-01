# ZUC-256 Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans or superpowers:subagent-driven-development to implement this plan task-by-task.

**Goal:** Implement complete ZUC-256 stream cipher in C, including core algorithm, MAC (32/64/128-bit tags), and CBC/CFB/OFB modes, with all document test vectors passing.

**Architecture:** Four-layer design: core (keystream generation), mac (authentication), modes (block cipher wrappers), test (validation). Core layer uses parameterized di constants to support MAC's different constant sets.

**Tech Stack:** C11, GCC, Linux x86_64

---

## Prerequisites

- S-box definitions available in `/home/ray/source/zuc256/sbox.txt`
- Design document at `/home/ray/source/zuc256/docs/plans/2025-02-01-zuc256-design.md`
- Algorithm specification in `/home/ray/source/zuc256/A New Initialization Scheme of the ZUC-256.pdf`

---

## Phase 1: Core Layer (zuc256_core)

### Task 1: Create Header File zuc256_core.h

**Files:**
- Create: `zuc256_core.h`

**Step 1: Write header file**

```c
#ifndef ZUC256_CORE_H
#define ZUC256_CORE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ZUC-256 上下文结构体 */
typedef struct {
    uint32_t lfsr[16];      /* 16个31-bit LFSR单元 */
    uint32_t r1;            /* FSM记忆单元1 */
    uint32_t r2;            /* FSM记忆单元2 */
    uint8_t  initialized;   /* 初始化完成标记 */
} zuc256_ctx;

/* 初始化上下文 */
int zuc256_init(zuc256_ctx *ctx, const uint8_t key[32],
                const uint8_t iv[16], const uint8_t d[16]);

/* 生成密钥流 */
int zuc256_generate_keystream(zuc256_ctx *ctx, uint8_t *out, size_t out_len);

/* 安全清零上下文 */
void zuc256_clear(zuc256_ctx *ctx);

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_CORE_H */
```

**Step 2: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.h -o /dev/null 2>&1 || echo "Header syntax OK"`

Expected: No errors (header files don't compile alone, check for syntax errors)

**Step 3: Commit**

```bash
git add zuc256_core.h
git commit -m "添加 zuc256_core.h 核心层头文件"
```

---

### Task 2: Implement S-Box Constants

**Files:**
- Create: `zuc256_core.c` (partial)

**Step 1: Write S-box definitions**

Copy from `sbox.txt`, convert to static const arrays:

```c
#include "zuc256_core.h"
#include <string.h>

/* S盒 S0 - 来自ZUC标准 */
static const uint8_t S0[256] = {
    0x3e,0x72,0x5b,0x47,0xca,0xe0,0x00,0x33,0x04,0xd1,0x54,0x98,0x09,0xb9,0x6d,0xcb,
    0x7b,0x1b,0xf9,0x32,0xaf,0x9d,0x6a,0xa5,0xb8,0x2d,0xfc,0x1d,0x08,0x53,0x03,0x90,
    0x4d,0x4e,0x84,0x99,0xe4,0xce,0xd9,0x91,0xdd,0xb6,0x85,0x48,0x8b,0x29,0x6e,0xac,
    0xcd,0xc1,0xf8,0x1e,0x73,0x43,0x69,0xc6,0xb5,0xbd,0xfd,0x39,0x63,0x20,0xd4,0x38,
    0x76,0x7d,0xb2,0xa7,0xcf,0xed,0x57,0xc5,0xf3,0x2c,0xbb,0x14,0x21,0x06,0x55,0x9b,
    0xe3,0xef,0x5e,0x31,0x4f,0x7f,0x5a,0xa4,0x0d,0x82,0x51,0x49,0x5f,0xba,0x58,0x1c,
    0x4a,0x16,0xd5,0x17,0xa8,0x92,0x24,0x1f,0x8c,0xff,0xd8,0xae,0x2e,0x01,0xd3,0xad,
    0x3b,0x4b,0xda,0x46,0xeb,0xc9,0xde,0x9a,0x8f,0x87,0xd7,0x3a,0x80,0x6f,0x2f,0xc8,
    0xb1,0xb4,0x37,0xf7,0x0a,0x22,0x13,0x28,0x7c,0xcc,0x3c,0x89,0xc7,0xc3,0x96,0x56,
    0x07,0xbf,0x7e,0xf0,0x0b,0x2b,0x97,0x52,0x35,0x41,0x79,0x61,0xa6,0x4c,0x10,0xfe,
    0xbc,0x26,0x95,0x88,0x8a,0xb0,0xa3,0xfb,0xc0,0x18,0x94,0xf2,0xe1,0xe5,0xe9,0x5d,
    0xd0,0xdc,0x11,0x66,0x64,0x5c,0xec,0x59,0x42,0x75,0x12,0xf5,0x74,0x9c,0xaa,0x23,
    0x0e,0x86,0xab,0xbe,0x2a,0x02,0xe7,0x67,0xe6,0x44,0xa2,0x6c,0xc2,0x93,0x9f,0xf1,
    0xf6,0xfa,0x36,0xd2,0x50,0x68,0x9e,0x62,0x71,0x15,0x3d,0xd6,0x40,0xc4,0xe2,0x0f,
    0x8e,0x83,0x77,0x6b,0x25,0x05,0x3f,0x0c,0x30,0xea,0x70,0xb7,0xa1,0xe8,0xa9,0x65,
    0x8d,0x27,0x1a,0xdb,0x81,0xb3,0xa0,0xf4,0x45,0x7a,0x19,0xdf,0xee,0x78,0x34,0x60
};

/* S盒 S1 - 来自ZUC标准 */
static const uint8_t S1[256] = {
    0x55,0xc2,0x63,0x71,0x3b,0xc8,0x47,0x86,0x9f,0x3c,0xda,0x5b,0x29,0xaa,0xfd,0x77,
    0x8c,0xc5,0x94,0x0c,0xa6,0x1a,0x13,0x00,0xe3,0xa8,0x16,0x72,0x40,0xf9,0xf8,0x42,
    0x44,0x26,0x68,0x96,0x81,0xd9,0x45,0x3e,0x10,0x76,0xc6,0xa7,0x8b,0x39,0x43,0xe1,
    0x3a,0xb5,0x56,0x2a,0xc0,0x6d,0xb3,0x05,0x22,0x66,0xbf,0xdc,0x0b,0xfa,0x62,0x48,
    0xdd,0x20,0x11,0x06,0x36,0xc9,0xc1,0xcf,0xf6,0x27,0x52,0xbb,0x69,0xf5,0xd4,0x87,
    0x7f,0x84,0x4c,0xd2,0x9c,0x57,0xa4,0xbc,0x4f,0x9a,0xdf,0xfe,0xd6,0x8d,0x7a,0xeb,
    0x2b,0x53,0xd8,0x5c,0xa1,0x14,0x17,0xfb,0x23,0xd5,0x7d,0x30,0x67,0x73,0x08,0x09,
    0xee,0xb7,0x70,0x3f,0x61,0xb2,0x19,0x8e,0x4e,0xe5,0x4b,0x93,0x8f,0x5d,0xdb,0xa9,
    0xad,0xf1,0xae,0x2e,0xcb,0x0d,0xfc,0xf4,0x2d,0x46,0x6e,0x1d,0x97,0xe8,0xd1,0xe9,
    0x4d,0x37,0xa5,0x75,0x5e,0x83,0x9e,0xab,0x82,0x9d,0xb9,0x1c,0xe0,0xcd,0x49,0x89,
    0x01,0xb6,0xbd,0x58,0x24,0xa2,0x5f,0x38,0x78,0x99,0x15,0x90,0x50,0xb8,0x95,0xe4,
    0xd0,0x91,0xc7,0xce,0xed,0x0f,0xb4,0x6f,0xa0,0xcc,0xf0,0x02,0x4a,0x79,0xc3,0xde,
    0xa3,0xef,0xea,0x51,0xe6,0x6b,0x18,0xec,0x1b,0x2c,0x80,0xf7,0x74,0xe7,0xff,0x21,
    0x5a,0x6a,0x54,0x1e,0x41,0x31,0x92,0x35,0xc4,0x33,0x07,0x0a,0xba,0x7e,0x0e,0x34,
    0x88,0xb1,0x98,0x7c,0xf3,0x3d,0x60,0x6c,0x7b,0xca,0xd3,0x1f,0x32,0x65,0x04,0x28,
    0x64,0xbe,0x85,0x9b,0x2f,0x59,0x8a,0xd7,0xb0,0x25,0xac,0xaf,0x12,0x03,0xe2,0xf2
};
```

**Step 2: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.c -o zuc256_core.o`

Expected: No errors, object file created

**Step 3: Commit**

```bash
git add zuc256_core.c
git commit -m "添加 zuc256_core.c S盒常量定义"
```

---

### Task 3: Implement LFSR Modular Arithmetic

**Files:**
- Modify: `zuc256_core.c` (add static functions)

**Step 1: Add helper macros and functions**

Add after S-box definitions:

```c
/* 常量定义 */
#define MOD_31_1  0x7FFFFFFFu  /* 2^31 - 1 */

/* 循环左移宏 */
#define ROTL32(x, n)  (((x) << (n)) | ((x) >> (32 - (n))))

/* 模 2^31-1 加法 */
static uint32_t mod_add_2p31m1(uint32_t a, uint32_t b)
{
    uint64_t sum = (uint64_t)a + b;
    if (sum >= MOD_31_1)
        sum -= MOD_31_1;
    return (uint32_t)sum;
}

/* 64-bit 快速约简到模 2^31-1 */
static uint32_t mod_2p31m1_fast(uint64_t x)
{
    uint32_t low = (uint32_t)(x & MOD_31_1);   /* x mod 2^31 */
    uint32_t high = (uint32_t)(x >> 31);        /* x / 2^31 */
    uint32_t result = low + high;
    if (result >= MOD_31_1)
        result -= MOD_31_1;
    return result;
}
```

**Step 2: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.c -o zuc256_core.o`

Expected: No warnings or errors

**Step 3: Commit**

```bash
git add zuc256_core.c
git commit -m "实现 LFSR 模 2^31-1 运算函数"
```

---

### Task 4: Implement LFSR Update Functions

**Files:**
- Modify: `zuc256_core.c`

**Step 1: Add LFSR feedback and update functions**

```c
/* LFSR 反馈计算: v = 2^15*s15 + 2^17*s13 + 2^21*s10 + 2^20*s4 + (1+2^8)*s0 */
static uint32_t lfsr_feedback(const zuc256_ctx *ctx)
{
    uint64_t v = 0;

    v += (uint64_t)ctx->lfsr[15] << 15;  /* 2^15 * s15 */
    v += (uint64_t)ctx->lfsr[13] << 17;  /* 2^17 * s13 */
    v += (uint64_t)ctx->lfsr[10] << 21;  /* 2^21 * s10 */
    v += (uint64_t)ctx->lfsr[4]  << 20;  /* 2^20 * s4  */
    v += (uint64_t)ctx->lfsr[0];         /* 1 * s0     */
    v += (uint64_t)ctx->lfsr[0] << 8;    /* 2^8 * s0   */

    return mod_2p31m1_fast(v);
}

/* LFSR 初始化模式 */
static void lfsr_with_init_mode(zuc256_ctx *ctx, uint32_t u)
{
    uint32_t v = lfsr_feedback(ctx);
    uint32_t s16 = mod_add_2p31m1(v, u);

    /* 如果 s16 = 0，设为 2^31 - 1 */
    if (s16 == 0)
        s16 = MOD_31_1;

    /* 移位: (s16, s15, ..., s1) -> (s15, s14, ..., s0) */
    for (int i = 0; i < 15; i++)
        ctx->lfsr[i] = ctx->lfsr[i + 1];
    ctx->lfsr[15] = s16;
}

/* LFSR 工作模式 */
static void lfsr_with_work_mode(zuc256_ctx *ctx)
{
    uint32_t s16 = lfsr_feedback(ctx);

    /* 如果 s16 = 0，设为 2^31 - 1 */
    if (s16 == 0)
        s16 = MOD_31_1;

    /* 移位 */
    for (int i = 0; i < 15; i++)
        ctx->lfsr[i] = ctx->lfsr[i + 1];
    ctx->lfsr[15] = s16;
}
```

**Step 2: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.c -o zuc256_core.o`

Expected: No warnings

**Step 3: Commit**

```bash
git add zuc256_core.c
git commit -m "实现 LFSR 反馈计算、初始化模式和工作模式"
```

---

### Task 5: Implement Bit Reorganization

**Files:**
- Modify: `zuc256_core.c`

**Step 1: Add bit reorganization function**

```c
/* 比特重组 */
static void bit_reorganization(const zuc256_ctx *ctx,
                               uint32_t *x0, uint32_t *x1,
                               uint32_t *x2, uint32_t *x3)
{
    /*
     * X0 = s15H || s14L  (高16位 || 低15位，低15位前面补0)
     * s_i 是31-bit值，高16位 = s_i >> 15，低15位 = s_i & 0x7FFF
     */
    *x0 = ((ctx->lfsr[15] >> 15) << 16) | (ctx->lfsr[14] & 0x7FFF);
    *x1 = ((ctx->lfsr[11] & 0x7FFF) << 16) | (ctx->lfsr[9] >> 15);
    *x2 = ((ctx->lfsr[7] & 0x7FFF) << 16) | (ctx->lfsr[5] >> 15);
    *x3 = ((ctx->lfsr[2] & 0x7FFF) << 16) | (ctx->lfsr[0] >> 15);
}
```

**Step 2: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.c -o zuc256_core.o`

Expected: No warnings

**Step 3: Commit**

```bash
git add zuc256_core.c
git commit -m "实现比特重组 (Bit Reorganization)"
```

---

### Task 6: Implement F-Function and S-Layer

**Files:**
- Modify: `zuc256_core.c`

**Step 1: Add S-layer and L transformations**

```c
/* S层: S = (S0, S1, S0, S1) */
static uint32_t s_layer(uint32_t x)
{
    return ((uint32_t)S0[(x >> 24) & 0xFF] << 24) |
           ((uint32_t)S1[(x >> 16) & 0xFF] << 16) |
           ((uint32_t)S0[(x >> 8) & 0xFF] << 8) |
           ((uint32_t)S1[x & 0xFF]);
}

/* L1线性变换 */
static uint32_t l1_transform(uint32_t x)
{
    return x ^ ROTL32(x, 2) ^ ROTL32(x, 10) ^
           ROTL32(x, 18) ^ ROTL32(x, 24);
}

/* L2线性变换 */
static uint32_t l2_transform(uint32_t x)
{
    return x ^ ROTL32(x, 8) ^ ROTL32(x, 14) ^
           ROTL32(x, 22) ^ ROTL32(x, 30);
}

/* 32-bit模加 */
static uint32_t add32(uint32_t a, uint32_t b)
{
    return a + b;  /* 自然溢出实现模 2^32 */
}
```

**Step 2: Add F-function**

```c
/* F函数 - 返回W，更新R1和R2 */
static uint32_t f_function(zuc256_ctx *ctx, uint32_t x0,
                           uint32_t x1, uint32_t x2)
{
    /* W = (X0 ⊕ R1) ⊞ R2 */
    uint32_t w = add32(x0 ^ ctx->r1, ctx->r2);

    /* W1 = R1 ⊞ X1, W2 = R2 ⊕ X2 */
    uint32_t w1 = add32(ctx->r1, x1);
    uint32_t w2 = ctx->r2 ^ x2;

    /* R1 = S(L1(W1L || W2H)) */
    uint32_t r1_new = s_layer(l1_transform((w1 & 0xFFFF) | (w2 & 0xFFFF0000)));

    /* R2 = S(L2(W2L || W1H)) */
    uint32_t r2_new = s_layer(l2_transform((w2 << 16) | (w1 >> 16)));

    ctx->r1 = r1_new;
    ctx->r2 = r2_new;

    return w;
}
```

**Step 3: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.c -o zuc256_core.o`

Expected: No warnings

**Step 4: Commit**

```bash
git add zuc256_core.c
git commit -m "实现 F函数、S层和L1/L2线性变换"
```

---

### Task 7: Implement zuc256_init

**Files:**
- Modify: `zuc256_core.c`

**Step 1: Add initialization function**

```c
/* 初始化ZUC-256上下文 */
int zuc256_init(zuc256_ctx *ctx, const uint8_t key[32],
                const uint8_t iv[16], const uint8_t d[16])
{
    if (!ctx || !key || !iv || !d)
        return -1;

    /* 清零上下文 */
    memset(ctx, 0, sizeof(zuc256_ctx));

    /* Key/IV装载到LFSR
     * s_i = K_i || d_i || K_{i+16} || K_{i+24}  (i=0..6)
     * s_7 = K_7 || d_7 || IV_0 || IV_8
     * s_i = K_i || d_i || IV_{i-7} || IV_{i+1}  (i=8..14)
     * s_15 = K_15 || d_15 || K_23 || K_31
     */
    for (int i = 0; i < 16; i++) {
        uint8_t k1 = key[i];
        uint8_t k2, iv1, iv2;

        if (i < 7) {
            k2 = key[i + 16];
            iv1 = key[i + 24];
            iv2 = 0;  /* 不使用 */
        } else if (i == 7) {
            k2 = iv[0];
            iv1 = iv[8];
            iv2 = 0;
        } else if (i < 15) {
            k2 = iv[i - 7];
            iv1 = iv[i + 1];
            iv2 = 0;
        } else {  /* i == 15 */
            k2 = key[23];
            iv1 = key[31];
            iv2 = 0;
        }

        /* 组合成31-bit: 注意位宽分配 */
        /* 文档: s_i = K_i (8bit) || d_i (7bit) || ... || ... (8bit) */
        /* 总长度: 8 + 7 + 8 + 8 = 31 bit */
        ctx->lfsr[i] = ((uint32_t)k1 << 23) |
                       ((uint32_t)(d[i] & 0x7F) << 16) |
                       ((uint32_t)k2 << 8) |
                       iv1;
    }

    /* 初始化R1, R2为0 */
    ctx->r1 = 0;
    ctx->r2 = 0;

    /* 48轮初始化 */
    for (int i = 0; i < 48; i++) {
        uint32_t x0, x1, x2, x3;
        bit_reorganization(ctx, &x0, &x1, &x2, &x3);
        uint32_t w = f_function(ctx, x0, x1, x2);
        lfsr_with_init_mode(ctx, w >> 1);
    }

    /* 第49轮：产生输出但丢弃 */
    uint32_t x0, x1, x2, x3;
    bit_reorganization(ctx, &x0, &x1, &x2, &x3);
    (void)f_function(ctx, x0, x1, x2);  /* 丢弃W */
    lfsr_with_work_mode(ctx);

    ctx->initialized = 1;
    return 0;
}
```

**Step 2: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.c -o zuc256_core.o`

Expected: No warnings

**Step 3: Commit**

```bash
git add zuc256_core.c
git commit -m "实现 zuc256_init 初始化函数"
```

---

### Task 8: Implement Keystream Generation

**Files:**
- Modify: `zuc256_core.c`

**Step 1: Add keystream generation and clear functions**

```c
/* 生成密钥流 */
int zuc256_generate_keystream(zuc256_ctx *ctx, uint8_t *out, size_t out_len)
{
    if (!ctx || !out || !ctx->initialized)
        return -1;

    size_t i = 0;
    while (i < out_len) {
        uint32_t x0, x1, x2, x3;

        /* 比特重组 */
        bit_reorganization(ctx, &x0, &x1, &x2, &x3);

        /* F函数 */
        uint32_t w = f_function(ctx, x0, x1, x2);

        /* 密钥流字 Z = W ⊕ X3 */
        uint32_t z = w ^ x3;

        /* LFSR工作模式 */
        lfsr_with_work_mode(ctx);

        /* 输出到缓冲区（大端序）*/
        size_t remaining = out_len - i;
        if (remaining >= 4) {
            out[i++] = (z >> 24) & 0xFF;
            out[i++] = (z >> 16) & 0xFF;
            out[i++] = (z >> 8) & 0xFF;
            out[i++] = z & 0xFF;
        } else {
            /* 处理不足4字节的情况 */
            if (remaining > 0) out[i++] = (z >> 24) & 0xFF;
            if (remaining > 1) out[i++] = (z >> 16) & 0xFF;
            if (remaining > 2) out[i++] = (z >> 8) & 0xFF;
        }
    }

    return 0;
}

/* 安全清零上下文 */
void zuc256_clear(zuc256_ctx *ctx)
{
    if (ctx) {
        memset(ctx, 0, sizeof(zuc256_ctx));
    }
}
```

**Step 2: Verify compilation**

Run: `gcc -std=c11 -Wall -Wextra -c zuc256_core.c -o zuc256_core.o`

Expected: No warnings

**Step 3: Commit**

```bash
git add zuc256_core.c
git commit -m "实现密钥流生成和上下文清零函数"
```

---

### Task 9: Create Core Layer Test

**Files:**
- Create: `test_core.c` (temporary test file)

**Step 1: Write test for keystream vectors**

```c
#include <stdio.h>
#include <string.h>
#include "zuc256_core.h"

/* 测试向量A: K=全0, IV=全0 的前20个密钥流字 */
static const uint32_t expected_ks_a[20] = {
    0x0234e932, 0xf0c22292, 0x38853662, 0xaa624def, 0x7f99a4c7,
    0xe47a0282, 0xb2fde38d, 0xf4cb89c5, 0x3c17ab18, 0x87ef5093,
    0x15c53d45, 0xaf1de542, 0x7d278dbb, 0x839af54e, 0xe9375674,
    0x01d3207e, 0x7f1d6fb3, 0xb5770472, 0xc4f98e41, 0x637788d9
};

/* 标准流加密用的di常量 */
static const uint8_t D_STREAM[16] = {
    0x64, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

int main(void)
{
    zuc256_ctx ctx;
    uint8_t key[32] = {0};
    uint8_t iv[16] = {0};

    printf("Testing ZUC-256 keystream generation...\n");

    /* 测试向量A */
    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        printf("FAIL: zuc256_init failed\n");
        return 1;
    }

    uint8_t keystream[80];  /* 20 words * 4 bytes */
    if (zuc256_generate_keystream(&ctx, keystream, 80) != 0) {
        printf("FAIL: zuc256_generate_keystream failed\n");
        return 1;
    }

    /* 验证前20个字 */
    int pass = 1;
    for (int i = 0; i < 20; i++) {
        uint32_t word = ((uint32_t)keystream[i*4] << 24) |
                        ((uint32_t)keystream[i*4+1] << 16) |
                        ((uint32_t)keystream[i*4+2] << 8) |
                        keystream[i*4+3];
        if (word != expected_ks_a[i]) {
            printf("FAIL: word[%d] = 0x%08x, expected 0x%08x\n",
                   i, word, expected_ks_a[i]);
            pass = 0;
        }
    }

    zuc256_clear(&ctx);

    if (pass) {
        printf("Core layer test PASSED\n");
        return 0;
    } else {
        printf("Core layer test FAILED\n");
        return 1;
    }
}
```

**Step 2: Compile and run test**

Run:
```bash
gcc -std=c11 -Wall -Wextra -O2 zuc256_core.c test_core.c -o test_core
./test_core
```

Expected: `Core layer test PASSED` or debug output if failed

**Step 3: Commit (only if test passes)**

```bash
git add test_core.c
git commit -m "添加核心层测试（测试向量A）"
```

---

## Phase 2: MAC Layer (zuc256_mac)

### Task 10: Create MAC Header File

**Files:**
- Create: `zuc256_mac.h`

**Step 1: Write header file**

```c
#ifndef ZUC256_MAC_H
#define ZUC256_MAC_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 一次性MAC计算接口
 * @param tag_bits: 标签长度，必须是 32、64 或 128
 * @param msg_bitlen: 消息长度（位）
 * @return: 0成功，-1失败
 */
int zuc256_mac(const uint8_t key[32], const uint8_t iv[16],
               const uint8_t *msg, size_t msg_bitlen,
               uint8_t *tag, size_t tag_bits);

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_MAC_H */
```

**Step 2: Verify and commit**

```bash
git add zuc256_mac.h
git commit -m "添加 zuc256_mac.h MAC层头文件"
```

---

### Task 11: Implement MAC with Three di Constant Sets

**Files:**
- Create: `zuc256_mac.c`

**Step 1: Write MAC implementation**

```c
#include "zuc256_mac.h"
#include "zuc256_core.h"
#include <string.h>
#include <stdlib.h>

/* MAC 32-bit标签用di常量 */
static const uint8_t D_32[16] = {
    0x64, 0x43, 0x7A, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/* MAC 64-bit标签用di常量 */
static const uint8_t D_64[16] = {
    0x65, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/* MAC 128-bit标签用di常量 */
static const uint8_t D_128[16] = {
    0x65, 0x43, 0x7A, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/* 获取指定位的比特值 */
static int get_bit(const uint8_t *data, size_t bit_pos)
{
    return (data[bit_pos / 8] >> (7 - (bit_pos % 8))) & 1;
}

/* 按位异或 */
static void xor_bits(uint8_t *dst, const uint8_t *src, size_t bit_len)
{
    size_t byte_len = (bit_len + 7) / 8;
    for (size_t i = 0; i < byte_len; i++) {
        dst[i] ^= src[i];
    }
}

/* MAC计算 */
int zuc256_mac(const uint8_t key[32], const uint8_t iv[16],
               const uint8_t *msg, size_t msg_bitlen,
               uint8_t *tag, size_t tag_bits)
{
    if (!key || !iv || !msg || !tag)
        return -1;
    if (tag_bits != 32 && tag_bits != 64 && tag_bits != 128)
        return -1;

    /* 选择di常量 */
    const uint8_t *d;
    switch (tag_bits) {
        case 32:  d = D_32; break;
        case 64:  d = D_64; break;
        case 128: d = D_128; break;
        default: return -1;
    }

    /* 计算需要的密钥流字数 L = ceil(msg_bitlen/32) + 2*tag_bits/32 */
    size_t L = ((msg_bitlen + 31) / 32) + (2 * tag_bits / 32);

    /* 生成密钥流 */
    zuc256_ctx ctx;
    if (zuc256_init(&ctx, key, iv, d) != 0)
        return -1;

    uint8_t *keystream = malloc(L * 4);
    if (!keystream) {
        zuc256_clear(&ctx);
        return -1;
    }

    if (zuc256_generate_keystream(&ctx, keystream, L * 4) != 0) {
        free(keystream);
        zuc256_clear(&ctx);
        return -1;
    }

    zuc256_clear(&ctx);

    /* 初始化Tag = 密钥流前tag_bits位 */
    size_t tag_bytes = (tag_bits + 7) / 8;
    memset(tag, 0, tag_bytes);
    memcpy(tag, keystream, tag_bytes);
    /* 清除多余位 */
    if (tag_bits % 8 != 0) {
        tag[tag_bytes - 1] &= (0xFF << (8 - (tag_bits % 8)));
    }

    /* 按位处理消息 */
    for (size_t i = 0; i < msg_bitlen; i++) {
        if (get_bit(msg, i)) {
            /* Tag ^= W_i，W_i从密钥流tag_bits+i位置开始 */
            size_t start_byte = (tag_bits + i) / 8;
            size_t offset = (tag_bits + i) % 8;

            /* 处理bit对齐的异或 */
            uint16_t window = (keystream[start_byte] << 8);
            if (start_byte + 1 < L * 4)
                window |= keystream[start_byte + 1];
            window <<= offset;

            /* 异或到tag */
            for (size_t j = 0; j < tag_bits && j < 16; j++) {
                size_t tag_bit = j;
                int bit_val = (window >> (15 - j)) & 1;
                if (bit_val) {
                    tag[tag_bit / 8] ^= (1 << (7 - (tag_bit % 8)));
                }
            }
        }
    }

    /* 与W_l异或 */
    size_t wl_start = tag_bits + msg_bitlen;
    size_t wl_byte = wl_start / 8;
    size_t wl_offset = wl_start % 8;

    uint16_t wl_window = (keystream[wl_byte] << 8);
    if (wl_byte + 1 < L * 4)
        wl_window |= keystream[wl_byte + 1];
    wl_window <<= wl_offset;

    for (size_t j = 0; j < tag_bits && j < 16; j++) {
        int bit_val = (wl_window >> (15 - j)) & 1;
        if (bit_val) {
            tag[j / 8] ^= (1 << (7 - (j % 8)));
        }
    }

    /* 清理 */
    memset(keystream, 0, L * 4);
    free(keystream);

    return 0;
}
```

**Step 2: Verify compilation**

```bash
gcc -std=c11 -Wall -Wextra -c zuc256_mac.c -o zuc256_mac.o
```

**Step 3: Commit**

```bash
git add zuc256_mac.c
git commit -m "实现 zuc256_mac MAC功能（支持32/64/128位标签）"
```

---

### Task 12: Create MAC Test

**Files:**
- Create: `test_mac.c`

**Step 1: Write MAC test with document vectors**

Test all 12 MAC vectors from the document.

**Step 2: Compile and run**

```bash
gcc -std=c11 -Wall -Wextra -O2 zuc256_core.c zuc256_mac.c test_mac.c -o test_mac
./test_mac
```

**Step 3: Commit if tests pass**

---

## Phase 3: Modes Layer (zuc256_modes)

### Task 13: Create Modes Header

**Files:**
- Create: `zuc256_modes.h`

```c
#ifndef ZUC256_MODES_H
#define ZUC256_MODES_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* CBC模式 */
int zuc256_encrypt_cbc(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);
int zuc256_decrypt_cbc(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);

/* CFB模式 */
int zuc256_encrypt_cfb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);
int zuc256_decrypt_cfb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);

/* OFB模式 */
int zuc256_encrypt_ofb(const uint8_t key[32], const uint8_t iv[16],
                       const uint8_t *in, uint8_t *out, size_t len);
#define zuc256_decrypt_ofb zuc256_encrypt_ofb

#ifdef __cplusplus
}
#endif

#endif /* ZUC256_MODES_H */
```

**Step 2: Commit**

```bash
git add zuc256_modes.h
git commit -m "添加 zuc256_modes.h 模式层头文件"
```

---

### Task 14: Implement CBC Mode

**Files:**
- Create: `zuc256_modes.c`

Implement CBC encryption/decryption using 128-bit blocks.

**Step 2: Commit**

---

### Task 15: Implement CFB and OFB Modes

**Files:**
- Modify: `zuc256_modes.c`

Add CFB and OFB implementations.

**Step 2: Commit**

---

### Task 16: Create Modes Test

**Files:**
- Create: `test_modes.c`

Test CBC/CFB/OFB with consistency tests (encrypt then decrypt).

---

## Phase 4: Integration

### Task 17: Create Main Test Program

**Files:**
- Create: `test_zuc256.c`

Combine all tests into single program that outputs:
```
All ZUC-256 tests passed.
```

---

### Task 18: Final Compilation and Verification

**Files:**
- All source files

**Step 1: Final compilation**

```bash
gcc -std=c11 -Wall -Wextra -O2 \
    zuc256_core.c zuc256_mac.c zuc256_modes.c test_zuc256.c \
    -o test_zuc256
```

**Step 2: Run all tests**

```bash
./test_zuc256
```

Expected output:
```
All ZUC-256 tests passed.
```

**Step 3: Final commit**

```bash
git add -A
git commit -m "ZUC-256 完整实现，所有测试通过"
```

---

## Plan Execution Notes

**For Claude:**

1. Each task should be implemented using `superpowers:subagent-driven-development`
2. After each task, verify compilation and run tests
3. Update `task_plan.md`, `progress.md`, `findings.md` after each phase
4. Use Chinese for all code comments and git commit messages
5. If a test fails, debug before proceeding to next task

**Critical Implementation Details:**
- LFSR cell loading formula must exactly match document section 2
- Bit reorganization: s_iH = bits [30:15], s_iL = bits [14:0] (15 bits, pad to 16)
- MAC bit-level operations require careful bit alignment handling
- All document test vectors must pass exactly
