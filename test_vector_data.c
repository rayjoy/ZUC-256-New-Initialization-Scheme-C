/*
 * ZUC-256 测试向量验证
 * 验证 zuc_256_test_data.txt 中的测试数据
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "zuc256_core.h"
#include "zuc256_mac.h"

/* 标准流加密用的 di 常量 */
static const uint8_t D_STREAM[16] = {
    0x64, 0x43, 0x7B, 0x2A, 0x11, 0x05, 0x51, 0x42,
    0x1A, 0x31, 0x18, 0x66, 0x14, 0x2E, 0x01, 0x5C
};

/* hex 字符串转字节数组 */
static void hex_to_bytes(const char *hex, uint8_t *bytes, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        unsigned int val;
        sscanf(hex + i*2, "%02x", &val);
        bytes[i] = (uint8_t)val;
    }
}

/* 打印字节数组为 hex 字符串 */
static void print_hex(const char *label, const uint8_t *data, size_t len)
{
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++) {
        printf("%02x", data[i]);
    }
    printf("\n");
}

int main(void)
{
    /* 测试数据 */
    const char *plaintext_hex = "2265226500213BEA2005001500000100003C0005002D0A833500600004EBE64AFF";
    const char *iv_hex = "070025AEE238017501935725E9DA1ADB";
    const char *intkey_hex = "16EDDD1F041FE04531023FAB97684A75F49A670BAF05F247FA6D2F1C4A8160F5";
    const char *enckey_hex = "03D1C35300A63F853BA6DA2E9FC2027226388540109857D26C6DF74CA5EE4150";
    const char *expected_cipher_hex = "6C21D0798A22F89F6ED04527E42E01766E311F042505E77417E8B8BD95CD92C5F6";
    const char *expected_mac_hex = "1C9A7C1859C26835";

    /* 解析数据 */
    size_t plaintext_len = strlen(plaintext_hex) / 2;  /* 34 字节 */
    size_t iv_len = strlen(iv_hex) / 2;                /* 16 字节 */
    size_t key_len = strlen(intkey_hex) / 2;           /* 32 字节 */

    uint8_t plaintext[64];
    uint8_t iv[16];
    uint8_t intkey[32];
    uint8_t enckey[32];
    uint8_t ciphertext[64];
    uint8_t decrypted[64];
    uint8_t mac[8];
    uint8_t expected_cipher[64];
    uint8_t expected_mac[8];

    hex_to_bytes(plaintext_hex, plaintext, plaintext_len);
    hex_to_bytes(iv_hex, iv, iv_len);
    hex_to_bytes(intkey_hex, intkey, key_len);
    hex_to_bytes(enckey_hex, enckey, key_len);
    hex_to_bytes(expected_cipher_hex, expected_cipher, plaintext_len);
    hex_to_bytes(expected_mac_hex, expected_mac, 8);

    printf("=== ZUC-256 测试向量验证 ===\n\n");

    print_hex("明文", plaintext, plaintext_len);
    print_hex("IV", iv, iv_len);
    print_hex("intKey", intkey, key_len);
    print_hex("encKey", enckey, key_len);
    print_hex("期望密文", expected_cipher, plaintext_len);
    print_hex("期望MAC", expected_mac, 8);
    printf("\n");

    /* 测试1: 使用 intKey + IV 初始化，验证流密码加密 */
    printf("--- 测试1: 流密码加密 (使用 intKey) ---\n");
    {
        zuc256_ctx ctx;

        if (zuc256_init(&ctx, intkey, iv, D_STREAM) != 0) {
            printf("FAIL: zuc256_init failed\n");
            return 1;
        }

        uint8_t keystream[64];
        if (zuc256_generate_keystream(&ctx, keystream, plaintext_len) != 0) {
            printf("FAIL: zuc256_generate_keystream failed\n");
            zuc256_clear(&ctx);
            return 1;
        }

        /* 加密: C = P XOR keystream */
        for (size_t i = 0; i < plaintext_len; i++) {
            ciphertext[i] = plaintext[i] ^ keystream[i];
        }

        print_hex("实际密文", ciphertext, plaintext_len);
        print_hex("期望密文", expected_cipher, plaintext_len);

        if (memcmp(ciphertext, expected_cipher, plaintext_len) == 0) {
            printf("RESULT: 密文匹配!\n");
        } else {
            printf("RESULT: 密文不匹配\n");
        }

        zuc256_clear(&ctx);
    }
    printf("\n");

    /* 测试2: 使用 encKey + IV 验证 MAC */
    printf("--- 测试2: MAC 生成 (使用 encKey, 64-bit) ---\n");
    {
        if (zuc256_mac(enckey, iv, plaintext, plaintext_len * 8, mac, 64) != 0) {
            printf("FAIL: zuc256_mac failed\n");
            return 1;
        }

        print_hex("实际MAC", mac, 8);
        print_hex("期望MAC", expected_mac, 8);

        if (memcmp(mac, expected_mac, 8) == 0) {
            printf("RESULT: MAC 匹配!\n");
        } else {
            printf("RESULT: MAC 不匹配\n");
        }
    }
    printf("\n");

    /* 测试3: 使用 encKey 进行加密（如果 encKey 是实际加密密钥） */
    printf("--- 测试3: 使用 encKey 进行加密 ---\n");
    {
        zuc256_ctx ctx;

        if (zuc256_init(&ctx, enckey, iv, D_STREAM) != 0) {
            printf("FAIL: zuc256_init failed\n");
            return 1;
        }

        uint8_t keystream[64];
        if (zuc256_generate_keystream(&ctx, keystream, plaintext_len) != 0) {
            printf("FAIL: zuc256_generate_keystream failed\n");
            zuc256_clear(&ctx);
            return 1;
        }

        uint8_t cipher2[64];
        for (size_t i = 0; i < plaintext_len; i++) {
            cipher2[i] = plaintext[i] ^ keystream[i];
        }

        print_hex("实际密文(encKey)", cipher2, plaintext_len);
        print_hex("期望密文", expected_cipher, plaintext_len);

        if (memcmp(cipher2, expected_cipher, plaintext_len) == 0) {
            printf("RESULT: 密文匹配!\n");
        } else {
            printf("RESULT: 密文不匹配\n");
        }

        zuc256_clear(&ctx);
    }
    printf("\n");

    /* 测试4: 使用 intKey 生成 MAC */
    printf("--- 测试4: MAC 生成 (使用 intKey, 64-bit) ---\n");
    {
        if (zuc256_mac(intkey, iv, plaintext, plaintext_len * 8, mac, 64) != 0) {
            printf("FAIL: zuc256_mac failed\n");
            return 1;
        }

        print_hex("实际MAC(intKey)", mac, 8);
        print_hex("期望MAC", expected_mac, 8);

        if (memcmp(mac, expected_mac, 8) == 0) {
            printf("RESULT: MAC 匹配!\n");
        } else {
            printf("RESULT: MAC 不匹配\n");
        }
    }
    printf("\n");

    /* 测试5: 使用 intKey + encKey 组合密钥 */
    printf("--- 测试5: 组合密钥测试 (intKey XOR encKey) ---\n");
    {
        uint8_t combined_key[32];
        for (size_t i = 0; i < 32; i++) {
            combined_key[i] = intkey[i] ^ enckey[i];
        }

        zuc256_ctx ctx;
        if (zuc256_init(&ctx, combined_key, iv, D_STREAM) != 0) {
            printf("FAIL: zuc256_init failed\n");
            return 1;
        }

        uint8_t keystream[64];
        if (zuc256_generate_keystream(&ctx, keystream, plaintext_len) != 0) {
            printf("FAIL: zuc256_generate_keystream failed\n");
            zuc256_clear(&ctx);
            return 1;
        }

        uint8_t cipher3[64];
        for (size_t i = 0; i < plaintext_len; i++) {
            cipher3[i] = plaintext[i] ^ keystream[i];
        }

        print_hex("实际密文(组合密钥)", cipher3, plaintext_len);
        print_hex("期望密文", expected_cipher, plaintext_len);

        if (memcmp(cipher3, expected_cipher, plaintext_len) == 0) {
            printf("RESULT: 密文匹配!\n");
        } else {
            printf("RESULT: 密文不匹配\n");
        }

        zuc256_clear(&ctx);
    }
    printf("\n");

    /* 测试6: 使用 128-bit MAC */
    printf("--- 测试6: MAC 生成 (使用 encKey, 128-bit) ---\n");
    {
        uint8_t mac128[16];
        if (zuc256_mac(enckey, iv, plaintext, plaintext_len * 8, mac128, 128) != 0) {
            printf("FAIL: zuc256_mac failed\n");
            return 1;
        }

        print_hex("实际MAC(128-bit)", mac128, 16);

        /* 期望 MAC 是 64-bit，取前 8 字节 */
        print_hex("期望MAC(64-bit)", expected_mac, 8);
    }
    printf("\n");

    /* 测试7: 解密验证 */
    printf("--- 测试7: 解密验证 (使用 intKey) ---\n");
    {
        zuc256_ctx ctx;

        if (zuc256_init(&ctx, intkey, iv, D_STREAM) != 0) {
            printf("FAIL: zuc256_init failed\n");
            return 1;
        }

        uint8_t keystream[64];
        if (zuc256_generate_keystream(&ctx, keystream, plaintext_len) != 0) {
            printf("FAIL: zuc256_generate_keystream failed\n");
            zuc256_clear(&ctx);
            return 1;
        }

        /* 解密: P = C XOR keystream */
        for (size_t i = 0; i < plaintext_len; i++) {
            decrypted[i] = ciphertext[i] ^ keystream[i];
        }

        print_hex("解密明文", decrypted, plaintext_len);
        print_hex("原始明文", plaintext, plaintext_len);

        if (memcmp(decrypted, plaintext, plaintext_len) == 0) {
            printf("RESULT: 解密成功!\n");
        } else {
            printf("RESULT: 解密失败\n");
        }

        zuc256_clear(&ctx);
    }

    printf("\n=== 测试完成 ===\n");
    return 0;
}
