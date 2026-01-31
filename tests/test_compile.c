/**
 * @file test_compile.c
 * @brief Simple compilation test for ZUC-256 header files
 *
 * This file tests that all header files can be compiled without errors.
 */

#include "../src/zuc256_core.h"

int main(void) {
    // Test that types and constants are accessible
    zuc256_state_t state;
    zuc256_word_t word = 0;

    // Test that macros work
    uint32_t mask = ZUC256_WORD_MASK;
    size_t key_size = ZUC256_KEY_SIZE;
    size_t iv_size = ZUC256_IV_SIZE;

    // Suppress unused variable warnings
    (void)state;
    (void)word;
    (void)mask;
    (void)key_size;
    (void)iv_size;

    return 0;
}
