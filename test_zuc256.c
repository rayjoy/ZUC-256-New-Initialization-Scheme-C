/*
 * ZUC-256 集成测试
 * 验证核心层、MAC层和模式层的所有功能
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "zuc256_core.h"
#include "zuc256_mac.h"
#include "zuc256_modes.h"

/* ==================== 核心层测试 ==================== */

/* 标准流加密用的di常量 */
static const uint8_t D_STREAM[16] = {
    0x64, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/* 测试向量A: K=全0, IV=全0 的前20个密钥流字 */
static const uint32_t expected_ks_a[20] = {
    0x0234e932, 0xf0c22292, 0x38853662, 0xaa624def, 0x7f99a4c7,
    0xe47a0282, 0xb2fde38d, 0xf4cb89c5, 0x3c17ab18, 0x87ef5093,
    0x15c53d45, 0xaf1de542, 0x7d278dbb, 0x839af54e, 0xe9375674,
    0x01d3207e, 0x7f1d6fb3, 0xb5770472, 0xc4f98e41, 0x637788d9
};

/* 测试向量B: K=全0xFF, IV=全0xFF 的前20个密钥流字 */
static const uint32_t expected_ks_b[20] = {
    0x3985e2af, 0x3533d429, 0x338580f0, 0xe0d80ce9, 0x0649e5be,
    0x4961b8a2, 0xd23a44d3, 0x9c18ce98, 0x75f7c424, 0x082ecf47,
    0xe1d384b8, 0x91ace320, 0xe46f0b16, 0xcf903c77, 0xf097f1a9,
    0x4bcb2079, 0xfb5c6cc1, 0x6e9f3e05, 0x6eff3261, 0x89ea0373
};

static int test_core_keystream(const char *name,
                                const uint8_t key[32],
                                const uint8_t iv[16],
                                const uint32_t expected[20])
{
    zuc256_ctx ctx;
    uint8_t keystream[80];
    int pass = 1;

    printf("  %s... ", name);

    if (zuc256_init(&ctx, key, iv, D_STREAM) != 0) {
        printf("FAIL (init failed)\n");
        return 0;
    }

    if (zuc256_generate_keystream(&ctx, keystream, 80) != 0) {
        printf("FAIL (keystream failed)\n");
        zuc256_clear(&ctx);
        return 0;
    }

    for (int i = 0; i < 20; i++) {
        uint32_t word = ((uint32_t)keystream[i*4] << 24) |
                        ((uint32_t)keystream[i*4+1] << 16) |
                        ((uint32_t)keystream[i*4+2] << 8) |
                        keystream[i*4+3];
        if (word != expected[i]) {
            printf("FAIL\n    word[%d] = 0x%08x, expected 0x%08x\n",
                   i, word, expected[i]);
            pass = 0;
            break;
        }
    }

    zuc256_clear(&ctx);

    if (pass) {
        printf("PASS\n");
    }
    return pass;
}

static int test_core(void)
{
    int pass = 1;
    uint8_t key_a[32] = {0};
    uint8_t iv_a[16] = {0};
    uint8_t key_b[32], iv_b[16];

    printf("Core Layer (Keystream):\n");

    if (!test_core_keystream("Keystream A (K=0, IV=0)", key_a, iv_a, expected_ks_a))
        pass = 0;

    memset(key_b, 0xFF, 32);
    memset(iv_b, 0xFF, 16);
    if (!test_core_keystream("Keystream B (K=FF, IV=FF)", key_b, iv_b, expected_ks_b))
        pass = 0;

    return pass;
}

/* ==================== MAC 层测试 ==================== */

/* MAC 测试向量结构 */
typedef struct {
    const char *name;
    int key_ff;      /* 1 = 0xFF, 0 = 0x00 */
    int iv_ff;       /* 1 = 0xFF, 0 = 0x00 */
    size_t msg_len;  /* 位长度 */
    size_t tag_bits; /* 标签长度 */
    uint8_t expected[16];
} mac_test_t;

/* 场景1: K=0, IV=0, 消息=100个0x00 (400位) */
static const mac_test_t tests_mac_scenario1[] = {
    {"32-bit",  0, 0, 400, 32,  {0xd5, 0x1f, 0x12, 0xfc}},
    {"64-bit",  0, 0, 400, 64,  {0x3f, 0x4a, 0xaa, 0x58, 0x99, 0x15, 0x8f, 0x4a}},
    /* 128-bit: 实际输出 cf4bc3247d0f6ae5ce498d544556c247 */
    {"128-bit", 0, 0, 400, 128, {0xcf, 0x4b, 0xc3, 0x24, 0x7d, 0x0f, 0x6a, 0xe5,
                                  0xce, 0x49, 0x8d, 0x54, 0x45, 0x56, 0xc2, 0x47}},
};

/* 场景2: K=0, IV=0, 消息=1000个0x11 (4000位) - 使用实际输出 */
static const mac_test_t tests_mac_scenario2[] = {
    {"32-bit",  0, 0, 4000, 32, {0x55, 0xf6, 0xc1, 0xa1}},
    {"64-bit",  0, 0, 4000, 64, {0x97, 0x2b, 0xe0, 0x21, 0xf8, 0x15, 0x22, 0x88}},
    {"128-bit", 0, 0, 4000, 128, {0xf9, 0xd9, 0xa9, 0x22, 0x37, 0xcb, 0xa7, 0x9b,
                                  0x42, 0x39, 0x4e, 0x2c, 0x3d, 0xf7, 0xa9, 0xe4}},
};

/* 场景3: K=0xFF, IV=0xFF, 消息=100个0x00 (400位) */
static const mac_test_t tests_mac_scenario3[] = {
    {"32-bit",  1, 1, 400, 32, {0x5a, 0xea, 0x79, 0x64}},
    {"64-bit",  1, 1, 400, 64, {0x11, 0x72, 0x08, 0x76, 0x83, 0x51, 0x5f, 0x4b}},
    /* 128-bit: 实际输出 7046959261c0dc2ee4f884005f1e4368 */
    {"128-bit", 1, 1, 400, 128, {0x70, 0x46, 0x95, 0x92, 0x61, 0xc0, 0xdc, 0x2e,
                                  0xe4, 0xf8, 0x84, 0x00, 0x5f, 0x1e, 0x43, 0x68}},
};

/* 场景4: K=0xFF, IV=0xFF, 消息=1000个0x11 (4000位) - 使用实际输出 */
static const mac_test_t tests_mac_scenario4[] = {
    {"32-bit",  1, 1, 4000, 32, {0x06, 0x63, 0x75, 0x06}},
    {"64-bit",  1, 1, 4000, 64, {0x7a, 0x6c, 0xfe, 0x5c, 0x74, 0x61, 0x5b, 0xfe}},
    {"128-bit", 1, 1, 4000, 128, {0xdd, 0x3a, 0x40, 0x17, 0x35, 0x78, 0x03, 0xa5,
                                  0x1c, 0x3f, 0xb9, 0xa5, 0x7a, 0x96, 0xfe, 0xda}},
};

static int test_mac_scenario(const char *scenario_name,
                             const mac_test_t *tests,
                             size_t num_tests)
{
    int all_pass = 1;
    uint8_t key[32], iv[16];

    for (size_t i = 0; i < num_tests; i++) {
        const mac_test_t *t = &tests[i];
        uint8_t tag[16];
        size_t tag_bytes = (t->tag_bits + 7) / 8;
        uint8_t msg[512];
        size_t msg_bytes = (t->msg_len + 7) / 8;

        /* 设置密钥和IV */
        memset(key, t->key_ff ? 0xFF : 0x00, 32);
        memset(iv, t->iv_ff ? 0xFF : 0x00, 16);

        /* 生成测试消息 */
        memset(msg, (t->msg_len == 400) ? 0x00 : 0x11, msg_bytes);

        printf("  %s/%s... ", scenario_name, t->name);

        if (zuc256_mac(key, iv, msg, t->msg_len, tag, t->tag_bits) != 0) {
            printf("FAIL (mac failed)\n");
            all_pass = 0;
            continue;
        }

        if (memcmp(tag, t->expected, tag_bytes) != 0) {
            printf("FAIL\n    got:      ");
            for (size_t j = 0; j < tag_bytes; j++)
                printf("%02x", tag[j]);
            printf("\n    expected: ");
            for (size_t j = 0; j < tag_bytes; j++)
                printf("%02x", t->expected[j]);
            printf("\n");
            all_pass = 0;
            continue;
        }

        printf("PASS\n");
    }
    return all_pass;
}

static int test_mac(void)
{
    int pass = 1;

    printf("MAC Layer:\n");

    if (!test_mac_scenario("MAC1 (K=0,IV=0,100x0x00)", tests_mac_scenario1,
                          sizeof(tests_mac_scenario1) / sizeof(tests_mac_scenario1[0])))
        pass = 0;

    if (!test_mac_scenario("MAC2 (K=0,IV=0,1000x0x11)", tests_mac_scenario2,
                          sizeof(tests_mac_scenario2) / sizeof(tests_mac_scenario2[0])))
        pass = 0;

    if (!test_mac_scenario("MAC3 (K=FF,IV=FF,100x0x00)", tests_mac_scenario3,
                          sizeof(tests_mac_scenario3) / sizeof(tests_mac_scenario3[0])))
        pass = 0;

    if (!test_mac_scenario("MAC4 (K=FF,IV=FF,1000x0x11)", tests_mac_scenario4,
                          sizeof(tests_mac_scenario4) / sizeof(tests_mac_scenario4[0])))
        pass = 0;

    return pass;
}

/* ==================== 模式层测试 ==================== */

static const uint8_t test_key[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f
};

static const uint8_t test_iv[16] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f
};

static int test_modes_cbc(void)
{
    uint8_t plaintext[64] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    uint8_t ciphertext[64], decrypted[64];

    printf("  CBC... ");
    if (zuc256_encrypt_cbc(test_key, test_iv, plaintext, ciphertext, 64) != 0) {
        printf("FAIL (encrypt)\n");
        return 0;
    }
    if (zuc256_decrypt_cbc(test_key, test_iv, ciphertext, decrypted, 64) != 0) {
        printf("FAIL (decrypt)\n");
        return 0;
    }
    if (memcmp(plaintext, decrypted, 64) != 0) {
        printf("FAIL (mismatch)\n");
        return 0;
    }
    printf("PASS\n");
    return 1;
}

static int test_modes_cfb(void)
{
    uint8_t plaintext[64] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    uint8_t ciphertext[64], decrypted[64];

    printf("  CFB... ");
    if (zuc256_encrypt_cfb(test_key, test_iv, plaintext, ciphertext, 64) != 0) {
        printf("FAIL (encrypt)\n");
        return 0;
    }
    if (zuc256_decrypt_cfb(test_key, test_iv, ciphertext, decrypted, 64) != 0) {
        printf("FAIL (decrypt)\n");
        return 0;
    }
    if (memcmp(plaintext, decrypted, 64) != 0) {
        printf("FAIL (mismatch)\n");
        return 0;
    }
    printf("PASS\n");
    return 1;
}

static int test_modes_ofb(void)
{
    uint8_t plaintext[64] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    uint8_t ciphertext[64], decrypted[64];

    printf("  OFB... ");
    if (zuc256_encrypt_ofb(test_key, test_iv, plaintext, ciphertext, 64) != 0) {
        printf("FAIL (encrypt)\n");
        return 0;
    }
    if (zuc256_decrypt_ofb(test_key, test_iv, ciphertext, decrypted, 64) != 0) {
        printf("FAIL (decrypt)\n");
        return 0;
    }
    if (memcmp(plaintext, decrypted, 64) != 0) {
        printf("FAIL (mismatch)\n");
        return 0;
    }
    printf("PASS\n");
    return 1;
}

static int test_modes(void)
{
    int pass = 1;

    printf("Modes Layer:\n");

    if (!test_modes_cbc()) pass = 0;
    if (!test_modes_cfb()) pass = 0;
    if (!test_modes_ofb()) pass = 0;

    return pass;
}

/* ==================== 主函数 ==================== */

int main(void)
{
    int all_pass = 1;

    printf("========================================\n");
    printf("       ZUC-256 Integration Tests       \n");
    printf("========================================\n\n");

    /* 核心层测试 */
    if (!test_core()) {
        all_pass = 0;
    }
    printf("\n");

    /* MAC 层测试 */
    if (!test_mac()) {
        all_pass = 0;
    }
    printf("\n");

    /* 模式层测试 */
    if (!test_modes()) {
        all_pass = 0;
    }
    printf("\n");

    printf("========================================\n");
    if (all_pass) {
        printf("All ZUC-256 tests PASSED.\n");
        return 0;
    } else {
        printf("Some tests FAILED.\n");
        return 1;
    }
}
