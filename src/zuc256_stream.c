/**
 * @file zuc256_stream.c
 * @brief ZUC-256 Stream Encryption Implementation / ZUC-256 流式加密实现
 *
 * 本文件实现基于 ZUC-256 核心的流式加密和解密功能。
 * This file implements stream encryption and decryption based on ZUC-256 core.
 *
 * @note Stream Cipher Principle / 流式加密原理:
 *       Encryption: ciphertext[i] = plaintext[i] XOR keystream[i]
 *       Decryption: plaintext[i] = ciphertext[i] XOR keystream[i]
 *       Both operations are identical for stream ciphers / 加密和解密操作完全相同
 *
 * @date 2026-01-31
 * @author ZUC-256 Implementation Team
 */

#include "zuc256_stream.h"
#include "zuc256_core.h"
#include <string.h>

/* ============================================================================
 * Internal Helper Functions
 * 内部辅助函数
 * ============================================================================ */

/**
 * @brief Internal helper function to perform stream encryption/decryption
 *        内部辅助函数，执行流式加密/解密操作
 *
 * Stream cipher 原理 / Stream Cipher Principle:
 *   - Generate keystream from ZUC-256 state / 从 ZUC-256 状态生成密钥流
 *   - XOR input data with keystream / 将输入数据与密钥流进行 XOR 运算
 *   - Output result to output buffer / 将结果输出到输出缓冲区
 *
 * 算法步骤 / Algorithm Steps:
 *   1. Process data in 32-bit word blocks (4 bytes) for efficiency
 *      以 32 位字（4 字节）为单位处理数据以提高效率
 *   2. Handle remaining bytes (0-3 bytes) separately
 *      单独处理剩余字节（0-3 字节）
 *   3. Use host byte order for word-to-byte conversion (Decision A)
 *      使用主机字节序进行字到字节的转换（决策 A）
 *
 * @param state     ZUC-256 state (already initialized) / ZUC-256 状态（已初始化）
 * @param input     Pointer to input data buffer / 指向输入数据缓冲区的指针
 * @param output    Pointer to output data buffer / 指向输出数据缓冲区的指针
 * @param length    Data length in bytes / 数据长度（以字节为单位）
 *
 * @note 支持原地操作 / Supports in-place operation:
 *       input 和 output 可以指向同一地址 / input and output can point to same address
 *       当 input == output 时，XOR 操作直接在原缓冲区上进行
 *       When input == output, XOR operation is performed directly on the buffer
 *
 * @note 字节序说明 / Byte Order Note:
 *       This implementation uses host byte order (Decision A)
 *       本实现使用主机字节序（决策 A）
 *       - On x86_64 (little-endian): LSB first / 低字节在前
 *       - Results may differ on different architectures / 不同架构结果可能不同
 *
 * @date 2026-01-31
 */
static void stream_crypt(
    zuc256_state_t *state,
    const uint8_t *input,
    uint8_t *output,
    size_t length
) {
    /*
     * 计算完整字和剩余字节 / Calculate full words and remaining bytes
     * - full_words: 完整的 32 位字数量 / Number of complete 32-bit words
     * - remaining_bytes: 剩余的字节数量（0-3）/ Number of remaining bytes (0-3)
     */
    size_t full_words = length / 4;
    size_t remaining_bytes = length % 4;

    /*
     * Step 1: Process complete 32-bit words
     * 步骤 1：处理完整的 32 位字
     *
     * 优化说明 / Optimization Note:
     * - Process 4 bytes at a time using 32-bit keystream words
     *   使用 32 位密钥流字一次处理 4 个字节
     * - Reduces number of keystream generation calls
     *   减少密钥流生成调用次数
     * - Typical data will be processed in this loop
     *   典型数据将在此循环中处理
     */
    for (size_t i = 0; i < full_words; i++) {
        uint32_t keystream_word;

        /*
         * Generate one 32-bit keystream word
         * 生成一个 32 位密钥流字
         */
        zuc256_generate_keystream(state, &keystream_word, 1);

        /*
         * Convert 32-bit word to byte array using Big Endian (Network Byte Order)
         * 使用大端序（网络字节序）将 32 位字转换为字节数组
         *
         * Reason: ZUC standard specifies Big Endian Output
         * 原因：ZUC 标准指定大端序输出
         */
        uint8_t ks_bytes[4];
        ks_bytes[0] = (keystream_word >> 24) & 0xFF;
        ks_bytes[1] = (keystream_word >> 16) & 0xFF;
        ks_bytes[2] = (keystream_word >> 8) & 0xFF;
        ks_bytes[3] = (keystream_word) & 0xFF;

        /*
         * XOR 4 bytes of input with keystream
         * 将输入的 4 个字节与密钥流进行 XOR 运算
         *
         * 安全性 / Security:
         * - XOR is the core operation of stream ciphers
         *   XOR 是流密码的核心操作
         * - Reversible: plaintext XOR keystream = ciphertext
         *   可逆：明文 XOR 密钥流 = 密文
         * - ciphertext XOR keystream = plaintext
         *   密文 XOR 密钥流 = 明文
         *
         * 原地操作安全性 / In-place Operation Safety:
         * - Reading from input[i*4 + j] before writing to output[i*4 + j]
         *   在写入 output[i*4 + j] 之前读取 input[i*4 + j]
         * - When input == output, this still works correctly
         *   当 input == output 时，仍然可以正常工作
         */
        for (size_t j = 0; j < 4; j++) {
            output[i * 4 + j] = input[i * 4 + j] ^ ks_bytes[j];
        }
    }

    /*
     * Step 2: Process remaining bytes (0-3 bytes)
     * 步骤 2：处理剩余字节（0-3 字节）
     *
     * 处理说明 / Processing Note:
     * - Data length may not be multiple of 4 bytes
     *   数据长度可能不是 4 字节的整数倍
     * - Generate one more keystream word for remaining bytes
     *   为剩余字节再生成一个密钥流字
     * - Only use as many bytes as needed / 只使用所需的字节数
     *
     * 示例 / Example:
     * - If length = 10: full_words = 2, remaining_bytes = 2
     *   Processed bytes 0-7 in loop, bytes 8-9 here
     *   在循环中处理字节 0-7，这里处理字节 8-9
     */
    if (remaining_bytes > 0) {
        uint32_t keystream_word;

        /*
         * Generate keystream for remaining bytes
         * 为剩余字节生成密钥流
         */
        zuc256_generate_keystream(state, &keystream_word, 1);

        /*
         * Use Big Endian for remaining bytes as well
         */
        uint8_t ks_bytes[4];
        ks_bytes[0] = (keystream_word >> 24) & 0xFF;
        ks_bytes[1] = (keystream_word >> 16) & 0xFF;
        ks_bytes[2] = (keystream_word >> 8) & 0xFF;
        ks_bytes[3] = (keystream_word) & 0xFF;

        /*
         * XOR only the remaining bytes
         * 只对剩余字节进行 XOR 运算
         *
         * 安全性 / Security:
         * - Only use remaining_bytes from keystream word
         *   只使用密钥流字中的 remaining_bytes 个字节
         * - Unused keystream bytes are discarded
         *   未使用的密钥流字节被丢弃
         * - This is safe and doesn't affect cryptographic properties
         *   这是安全的，不影响加密属性
         */
        for (size_t j = 0; j < remaining_bytes; j++) {
            output[full_words * 4 + j] = input[full_words * 4 + j] ^ ks_bytes[j];
        }
    }
}

/* ============================================================================
 * Public API Functions
 * 公共 API 函数
 * ============================================================================ */

/**
 * @brief Encrypt data using ZUC-256 stream cipher
 *        使用 ZUC-256 流密码加密数据
 *
 * 加密流程 / Encryption Flow:
 *   1. Validate all input parameters / 验证所有输入参数
 *   2. Initialize ZUC-256 state with key and IV / 使用密钥和 IV 初始化 ZUC-256 状态
 *   3. Generate keystream and XOR with plaintext / 生成密钥流并与明文进行 XOR 运算
 *   4. Securely clear sensitive state data / 安全清空敏感状态数据
 *   5. Return success status / 返回成功状态
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param plaintext  Pointer to input plaintext data / 指向输入明文数据的指针
 * @param ciphertext Pointer to output ciphertext buffer / 指向输出密文缓冲区的指针
 * @param length     Data length in bytes / 数据长度（以字节为单位）
 *
 * @return ZUC256_SUCCESS (0) on success / 成功时返回 ZUC256_SUCCESS (0)
 *         ZUC256_ERROR_NULL_PTR (-1) if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_STATE (-4) if initialization fails / 初始化失败时返回
 *
 * @note 原地加密支持 / Supports in-place encryption:
 *       plaintext 和 ciphertext 可以指向同一地址
 *       plaintext and ciphertext can point to the same address
 *       Example: zuc256_encrypt_stream(key, iv, data, data, len)
 *       示例：zuc256_encrypt_stream(key, iv, data, data, len)
 *
 * @note 安全注意事项 / Security considerations:
 *       - IV must be unique for each encryption with the same key
 *         使用相同密钥时，每次加密的 IV 必须唯一
 *       - Never reuse (key, IV) pair / 永远不要重用 (key, IV) 对
 *       - Keystream must never be reused / 密钥流绝不能重用
 *       - Reusing keystream compromises security: XOR of two ciphertexts
 *         equals XOR of two plaintexts
 *         重用密钥流会危及安全：两个密文的 XOR 等于两个明文的 XOR
 *
 * @date 2026-01-31
 */
int zuc256_encrypt_stream(
    const uint8_t *key,
    const uint8_t *iv,
    const uint8_t *plaintext,
    uint8_t *ciphertext,
    size_t length
) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     *
     * 检查所有指针参数 / Check all pointer parameters
     * - NULL pointers would cause segmentation fault / NULL 指针会导致段错误
     * - Early detection prevents crashes / 早期检测可防止崩溃
     * - Returns consistent error code / 返回一致的错误码
     */
    if (key == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (iv == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (plaintext == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (ciphertext == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /*
     * Step 2: Initialize ZUC-256 state
     * 步骤 2：初始化 ZUC-256 状态
     *
     * 初始化说明 / Initialization Note:
     * - Creates internal state from key and IV / 从密钥和 IV 创建内部状态
     * - Performs 49-round initialization process / 执行 49 轮初始化过程
     * - State contains LFSR registers and FSM registers
     *   状态包含 LFSR 寄存器和 FSM 寄存器
     *
     * 错误处理 / Error Handling:
     * - If init fails, return error immediately / 如果初始化失败，立即返回错误
     * - Don't proceed with uninitialized state / 不要使用未初始化的状态继续
     */
    zuc256_state_t state;
    int ret = zuc256_init(key, iv, &state);
    if (ret != ZUC256_SUCCESS) {
        /*
         * 初始化失败 / Initialization failed
         * Possible causes / 可能原因:
         * - Invalid key format / 无效的密钥格式
         * - Invalid IV format / 无效的 IV 格式
         * - Internal error / 内部错误
         */
        return ret;
    }

    /*
     * Step 3: Perform encryption
     * 步骤 3：执行加密
     *
     * 调用内部辅助函数 / Call internal helper function
     * - stream_crypt handles both in-place and out-of-place
     *   stream_crypt 处理原地和异地两种情况
     * - Generates keystream and XORs with plaintext
     *   生成密钥流并与明文进行 XOR 运算
     * - Result stored in ciphertext buffer / 结果存储在密文缓冲区中
     */
    stream_crypt(&state, plaintext, ciphertext, length);

    /*
     * Step 4: Security cleanup - clear sensitive data
     * 步骤 4：安全清理 - 清空敏感数据
     *
     * 安全性说明 / Security Note:
     * - State contains key-derived sensitive information
     *   状态包含从密钥派生的敏感信息
     * - Clearing prevents information leakage through memory dumps
     *   清零可防止通过内存转储泄漏信息
     * - Uses memset to overwrite all bytes / 使用 memset 覆盖所有字节
     *
     * Note: Compiler optimizations may optimize away memset
     * 注意：编译器优化可能会优化掉 memset
     * - For production, consider using secure_clear() or volatile pointer
     *   生产环境建议使用 secure_clear() 或 volatile 指针
     * - Current implementation is basic / 当前实现为基础版本
     */
    memset(&state, 0, sizeof(zuc256_state_t));

    /*
     * Step 5: Return success
     * 步骤 5：返回成功
     *
     * 返回说明 / Return Note:
     * - ZUC256_SUCCESS (0) indicates successful encryption
     *   ZUC256_SUCCESS (0) 表示加密成功
     * - Caller can verify ciphertext length matches input length
     *   调用者可以验证密文长度与输入长度匹配
     */
    return ZUC256_SUCCESS;
}

/**
 * @brief Decrypt data using ZUC-256 stream cipher
 *        使用 ZUC-256 流密码解密数据
 *
 * 解密流程 / Decryption Flow:
 *   Stream cipher decryption is identical to encryption
 *   流密码解密与加密完全相同
 *
 *   原理说明 / Principle Explanation:
 *   - Encryption: C = P XOR K / 加密：C = P XOR K
 *   - Decryption: P = C XOR K / 解密：P = C XOR K
 *   - Same operation, different naming / 相同操作，不同命名
 *
 *   Therefore, this function simply calls zuc256_encrypt_stream()
 *   因此，此函数直接调用 zuc256_encrypt_stream()
 *
 * @param key        32-byte encryption key / 32 字节加密密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param ciphertext Pointer to input ciphertext data / 指向输入密文数据的指针
 * @param plaintext  Pointer to output plaintext buffer / 指向输出明文缓冲区的指针
 * @param length     Data length in bytes / 数据长度（以字节为单位）
 *
 * @return ZUC256_SUCCESS (0) on success / 成功时返回 ZUC256_SUCCESS (0)
 *         ZUC256_ERROR_NULL_PTR (-1) if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_STATE (-4) if initialization fails / 初始化失败时返回
 *
 * @note 原地解密支持 / Supports in-place decryption:
 *       ciphertext 和 plaintext 可以指向同一地址
 *       ciphertext and plaintext can point to the same address
 *       Example: zuc256_decrypt_stream(key, iv, data, data, len)
 *       示例：zuc256_decrypt_stream(key, iv, data, data, len)
 *
 * @note 实现细节 / Implementation detail:
 *       此函数内部直接调用 zuc256_encrypt_stream()
 *       This function internally calls zuc256_encrypt_stream() directly
 *       - No code duplication / 无代码重复
 *       - Single implementation to maintain / 只需维护一个实现
 *       - Ensures encryption and decryption are perfectly symmetric
 *         确保加密和解密完全对称
 *
 * @warning 安全警告 / Security Warning:
 *          IV must match the one used for encryption / 必须使用与加密相同的 IV
 *          Wrong IV will produce garbage output / 错误的 IV 会产生乱码输出
 *
 * @date 2026-01-31
 */
int zuc256_decrypt_stream(
    const uint8_t *key,
    const uint8_t *iv,
    const uint8_t *ciphertext,
    uint8_t *plaintext,
    size_t length
) {
    /*
     * 流密码性质 / Stream Cipher Property:
     * Decryption is identical to encryption for stream ciphers
     * 流密码的解密与加密完全相同
     *
     * 数学证明 / Mathematical Proof:
     * Let K = keystream, P = plaintext, C = ciphertext
     * 设 K = 密钥流，P = 明文，C = 密文
     * Encryption: C = P XOR K / 加密：C = P XOR K
     * Decryption: C XOR K = (P XOR K) XOR K = P XOR (K XOR K) = P XOR 0 = P
     * 解密：C XOR K = (P XOR K) XOR K = P XOR (K XOR K) = P XOR 0 = P
     *
     * 实现优势 / Implementation Advantage:
     * - Single code path to maintain / 只需维护一条代码路径
     * - No code duplication / 无代码重复
     * - Guaranteed symmetry / 保证对称性
     *
     * 调用说明 / Call Note:
     * Parameter mapping is straightforward:
     * 参数映射很直接：
     * - key: same / 相同
     * - iv: same / 相同
     * - ciphertext (input) → plaintext parameter (2nd function)
     *   ciphertext（输入）→ plaintext 参数（第二个函数）
     * - plaintext (output) → ciphertext parameter (2nd function)
     *   plaintext（输出）→ ciphertext 参数（第二个函数）
     * - length: same / 相同
     */
    return zuc256_encrypt_stream(key, iv, ciphertext, plaintext, length);
}
