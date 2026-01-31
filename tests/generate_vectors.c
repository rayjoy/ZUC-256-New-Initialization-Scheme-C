#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../src/zuc256_core.h"
#include "../src/zuc256_mac.h"

void print_hex(const char* label, const uint8_t* data, size_t len) {
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++) {
        printf("%02X", data[i]);
    }
    printf("\n");
}

void print_keystream(const char* label, const uint32_t* ks, size_t len) {
    printf("%s:\n", label);
    for (size_t i = 0; i < len; i++) {
        if (i % 4 == 0) printf("  ");
        printf("0x%08X", ks[i]);
        if (i < len - 1) printf(", ");
        if (i % 4 == 3) printf("\n");
    }
    if (len % 4 != 0) printf("\n");
}

int main() {
    printf("ZUC-256 Test Vector Generation (128-bit IV, Correct S-box)\n");
    printf("=============================================================\n\n");

    // Test Vector A: All-zero key and IV
    printf("Test Vector A: All-zero Key and IV\n");
    printf("------------------------------------\n");

    uint8_t key_a[32] = {0};
    uint8_t iv_a[16] = {0};

    print_hex("Key", key_a, 32);
    print_hex("IV", iv_a, 16);

    zuc256_state_t state;
    zuc256_init(key_a, iv_a, &state);

    printf("\nFSM State after initialization:\n");
    printf("  R1 = 0x%08X\n", state.R1);
    printf("  R2 = 0x%08X\n", state.R2);

    uint32_t keystream_a[20];
    zuc256_generate_keystream(&state, keystream_a, 20);

    printf("\nFirst 20 keystream words:\n");
    print_keystream("Z", keystream_a, 20);

    // Test Vector B: Non-zero key and IV
    printf("\n\n");
    printf("Test Vector B: Specific Key and IV\n");
    printf("-----------------------------------\n");

    uint8_t key_b[32];
    uint8_t iv_b[16];

    // Initialize with specific pattern
    for (int i = 0; i < 32; i++) key_b[i] = (uint8_t)i;
    for (int i = 0; i < 16; i++) iv_b[i] = (uint8_t)(0xFF - i);

    print_hex("Key", key_b, 32);
    print_hex("IV", iv_b, 16);

    zuc256_init(key_b, iv_b, &state);

    printf("\nFSM State after initialization:\n");
    printf("  R1 = 0x%08X\n", state.R1);
    printf("  R2 = 0x%08X\n", state.R2);

    uint32_t keystream_b[20];
    zuc256_generate_keystream(&state, keystream_b, 20);

    printf("\nFirst 20 keystream words:\n");
    print_keystream("Z", keystream_b, 20);

    // MAC Test Vectors
    printf("\n\n");
    printf("========================================\n");
    printf("MAC Test Vectors\n");
    printf("========================================\n");

    // MAC Test Vector 1: All-zero key and IV, simple message
    printf("\nMAC Test Vector 1: All-zero Key/IV, 128-bit Message\n");
    printf("----------------------------------------------------\n");

    uint8_t mac_key1[32] = {0};
    uint8_t mac_iv1[16] = {0};
    uint8_t message1[16] = "Hello World!!!!";  // 128 bits
    uint8_t tag32_1[4], tag64_1[8], tag128_1[16];

    print_hex("Key", mac_key1, 32);
    print_hex("IV", mac_iv1, 16);
    print_hex("Message (128 bits)", message1, 16);

    zuc256_mac(mac_key1, mac_iv1, message1, 128, tag32_1, 32);
    zuc256_mac(mac_key1, mac_iv1, message1, 128, tag64_1, 64);
    zuc256_mac(mac_key1, mac_iv1, message1, 128, tag128_1, 128);

    print_hex("MAC-32 Tag", tag32_1, 4);
    print_hex("MAC-64 Tag", tag64_1, 8);
    print_hex("MAC-128 Tag", tag128_1, 16);

    // MAC Test Vector 2: Specific key/IV, longer message
    printf("\n\nMAC Test Vector 2: Specific Key/IV, 256-bit Message\n");
    printf("---------------------------------------------------\n");

    uint8_t mac_key2[32];
    uint8_t mac_iv2[16];
    uint8_t message2[32] = "This is a test message!!!!!!";  // 256 bits
    uint8_t tag32_2[4], tag64_2[8], tag128_2[16];

    for (int i = 0; i < 32; i++) mac_key2[i] = (uint8_t)i;
    for (int i = 0; i < 16; i++) mac_iv2[i] = (uint8_t)(0xFF - i);

    print_hex("Key", mac_key2, 32);
    print_hex("IV", mac_iv2, 16);
    print_hex("Message (256 bits)", message2, 32);

    zuc256_mac(mac_key2, mac_iv2, message2, 256, tag32_2, 32);
    zuc256_mac(mac_key2, mac_iv2, message2, 256, tag64_2, 64);
    zuc256_mac(mac_key2, mac_iv2, message2, 256, tag128_2, 128);

    print_hex("MAC-32 Tag", tag32_2, 4);
    print_hex("MAC-64 Tag", tag64_2, 8);
    print_hex("MAC-128 Tag", tag128_2, 16);

    // MAC Test Vector 3: Non-byte-aligned message
    printf("\n\nMAC Test Vector 3: Non-byte-aligned Message (13 bits)\n");
    printf("-------------------------------------------------------\n");

    uint8_t mac_key3[32] = {0};
    uint8_t mac_iv3[16] = {0};
    uint8_t message3[2] = {0x1F, 0xF8};  // 13 bits: 1111111100010
    uint8_t tag32_3[4], tag64_3[8], tag128_3[16];

    print_hex("Key", mac_key3, 32);
    print_hex("IV", mac_iv3, 16);
    printf("Message (13 bits): 0x1FF8 -> bits: 1111111100010\n");

    zuc256_mac(mac_key3, mac_iv3, message3, 13, tag32_3, 32);
    zuc256_mac(mac_key3, mac_iv3, message3, 13, tag64_3, 64);
    zuc256_mac(mac_key3, mac_iv3, message3, 13, tag128_3, 128);

    print_hex("MAC-32 Tag", tag32_3, 4);
    print_hex("MAC-64 Tag", tag64_3, 8);
    print_hex("MAC-128 Tag", tag128_3, 16);

    return 0;
}
