#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../src/zuc256_core.h"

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

    return 0;
}
