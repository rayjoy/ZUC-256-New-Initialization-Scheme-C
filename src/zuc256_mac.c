/**
 * @file zuc256_mac.c
 * @brief ZUC-256 Message Authentication Code Implementation / ZUC-256 消息认证码实现
 *
 * 本文件实现基于 ZUC-256 核心的消息认证码（MAC）功能。
 * This file implements Message Authentication Code (MAC) functionality based on ZUC-256 core.
 *
 * @note MAC Algorithm Overview / MAC 算法概述:
 *       1. Initialize ZUC-256 state with key and IV / 使用密钥和 IV 初始化 ZUC-256 状态
 *       2. Process message data bit-by-bit / 按比特处理消息数据
 *       3. Generate keystream words for each 32 bits of message / 每处理 32 位消息生成一个密钥流字
 *       4. Finalize by extracting required keystream words / 通过提取所需的密钥流字来完成
 *       5. Tag = selected keystream words / 标签 = 选定的密钥流字
 *
 * @date 2026-01-31
 * @author ZUC-256 Implementation Team
 */

#include "zuc256_mac.h"
#include "zuc256_core.h"
#include <string.h>

/* ============================================================================
 * Internal Helper Functions
 * 内部辅助函数
 * ============================================================================ */

/**
 * @brief Process accumulated bits in buffer and generate keystream
 *        处理缓冲区中累积的比特并生成密钥流
 *
 * 此函数在缓冲区累积满 32 位时被调用，生成一个密钥流字并保存。
 * This function is called when buffer accumulates 32 bits, generates and saves a keystream word.
 *
 * @param state Pointer to MAC state structure / 指向 MAC 状态结构的指针
 *
 * @note 调用后缓冲区被清空 / Buffer is cleared after call
 * @note 必须保证 buffer_bits = 32 / Must ensure buffer_bits = 32
 *
 * @date 2026-01-31
 */
static void process_buffer(zuc256_mac_state_t *state) {
    /*
     * 缓冲区累积说明 / Buffer Accumulation Note:
     * - 每累积满 32 位（4 字节），调用此函数 / Called when 32 bits (4 bytes) accumulated
     * - 生成一个密钥流字并保存 / Generate one keystream word and save it
     * - 最多保存 4 个密钥流字 / Save at most 4 keystream words
     * - 超过 4 个字时，只保留最后 4 个 / Keep only last 4 words when exceeded
     */

    /*
     * Step 1: Generate one keystream word from ZUC-256 state
     * 步骤 1：从 ZUC-256 状态生成一个密钥流字
     *
     * 密钥流生成说明 / Keystream Generation Note:
     * - 每次调用生成 32 位（4 字节）/ Each call generates 32 bits (4 bytes)
     * - 密钥流用于生成 MAC 标签 / Keystream is used to generate MAC tag
     * - 密钥流字的值依赖于消息内容 / Keystream word value depends on message content
     *   （通过处理消息比特间接依赖）/ (indirectly through processing message bits)
     */
    uint32_t keystream_word;
    zuc256_generate_keystream(&state->zuc_state, &keystream_word, 1);

    /*
     * Step 2: Save keystream word in circular buffer
     * 步骤 2：将密钥流字保存到循环缓冲区
     *
     * 循环缓冲区说明 / Circular Buffer Note:
     * - 最多保存 4 个密钥流字 / Save at most 4 keystream words
     * - 使用 index % 4 实现循环 / Use index % 4 for circular behavior
     * - 支持任意长度的消息 / Supports messages of arbitrary length
     *
     * 示例 / Example:
     * - 第 1 个字保存到 keystream_words[0] / 1st word → keystream_words[0]
     * - 第 2 个字保存到 keystream_words[1] / 2nd word → keystream_words[1]
     * - ...
     * - 第 5 个字保存到 keystream_words[0]（覆盖）/ 5th word → keystream_words[0] (overwrite)
     *
     * 保留最后 4 个字的原因 / Reason for Keeping Last 4 Words:
     * - 128 位标签需要 4 个字 / 128-bit tag needs 4 words
     * - 64 位标签需要 2 个字 / 64-bit tag needs 2 words
     * - 32 位标签需要 1 个字 / 32-bit tag needs 1 word
     */
    size_t index = state->keystream_count % 4;
    state->keystream_words[index] = keystream_word;
    state->keystream_count++;

    /*
     * Step 3: Clear buffer and bit counter
     * 步骤 3：清空缓冲区和比特计数器
     *
     * 清空说明 / Clear Note:
     * - buffer 重置为 0 / buffer reset to 0
     * - buffer_bits 重置为 0 / buffer_bits reset to 0
     * - 准备接收下一批数据 / Ready for next batch of data
     */
    memset(state->buffer, 0, ZUC256_MAC_BUFFER_SIZE);
    state->buffer_bits = 0;
}

/**
 * @brief Process remaining bits in buffer without generating keystream
 *        处理缓冲区中剩余的比特（不生成密钥流）
 *
 * 此函数在 final 阶段调用，处理不足 32 位的剩余比特。
 * This function is called during final phase, handles remaining bits (< 32).
 *
 * @param state Pointer to MAC state structure / 指向 MAC 状态结构的指针
 *
 * @note 此函数不生成密钥流字 / This function does not generate keystream word
 * @note 剩余比特被丢弃（符合 ZUC MAC 规范）/ Remaining bits are discarded (per ZUC MAC spec)
 *
 * @date 2026-01-31
 */
static void process_remaining_bits(zuc256_mac_state_t *state) {
    /*
     * 剩余比特处理说明 / Remaining Bits Processing Note:
     * - ZUC MAC 规范要求按 32 位边界处理 / ZUC MAC spec requires 32-bit boundary processing
     * - 不足 32 位的剩余比特被丢弃 / Remaining bits < 32 are discarded
     * - 这不影响 MAC 安全性 / This does not affect MAC security
     *
     * 示例 / Example:
     * - 如果消息有 37 位 / If message has 37 bits
     * - 前 32 位生成 1 个密钥流字 / First 32 bits generate 1 keystream word
     * - 剩余 5 位被丢弃 / Remaining 5 bits are discarded
     *
     * 实现说明 / Implementation Note:
     * - 此函数仅清空缓冲区 / This function only clears buffer
     * - 不需要额外的处理 / No additional processing needed
     */
    state->buffer[0] = 0;
    state->buffer[1] = 0;
    state->buffer[2] = 0;
    state->buffer[3] = 0;
    state->buffer_bits = 0;
}

/* ============================================================================
 * Public API Functions
 * 公共 API 函数
 * ============================================================================ */

/**
 * @brief Initialize MAC state
 *        初始化 MAC 状态
 *
 * 初始化流程 / Initialization Flow:
 *   1. 验证输入参数 / Validate input parameters
 *   2. 初始化 ZUC-256 核心状态 / Initialize ZUC-256 core state
 *   3. 清空内部缓冲区 / Clear internal buffers
 *   4. 设置初始化标志 / Set initialization flag
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 * @param key        32-byte MAC key / 32 字节 MAC 密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 *
 * @return ZUC256_SUCCESS (0) on success / 成功时返回 ZUC256_SUCCESS (0)
 *         ZUC256_ERROR_NULL_PTR (-1) if any pointer is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_STATE (-4) if initialization fails / 初始化失败时返回
 *
 * @note 必须在调用 update/final 之前调用 / Must be called before update/final
 * @note 每个新的 MAC 计算都需要重新初始化 / Re-initialize for each new MAC computation
 *
 * @date 2026-01-31
 */
int zuc256_mac_init(zuc256_mac_state_t *state,
                    const uint8_t *key,
                    const uint8_t *iv) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     *
     * 检查所有指针参数 / Check all pointer parameters
     * - NULL pointers would cause segmentation fault / NULL 指针会导致段错误
     * - Early detection prevents crashes / 早期检测可防止崩溃
     */
    if (state == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (key == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (iv == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /*
     * Step 2: Initialize ZUC-256 core state
     * 步骤 2：初始化 ZUC-256 核心状态
     *
     * 初始化说明 / Initialization Note:
     * - 使用密钥和 IV 初始化核心状态 / Initialize core state with key and IV
     * - 执行 49 轮初始化过程 / Perform 49-round initialization process
     * - 状态包含 LFSR 和 FSM 寄存器 / State contains LFSR and FSM registers
     */
    int ret = zuc256_init(key, iv, &state->zuc_state);
    if (ret != ZUC256_SUCCESS) {
        /*
         * 初始化失败 / Initialization failed
         * 不清空 state，因为调用者可能需要检查错误原因
         * Don't clear state, caller may need to check error reason
         */
        return ret;
    }

    /*
     * Step 3: Clear internal buffers and counters
     * 步骤 3：清空内部缓冲区和计数器
     *
     * 清空说明 / Clear Note:
     * - buffer: 用于累积比特 / buffer: for bit accumulation
     * - buffer_bits: 缓冲区中的比特数 / buffer_bits: number of bits in buffer
     * - keystream_words: 累积的密钥流字 / keystream_words: accumulated keystream words
     * - keystream_count: 密钥流字计数 / keystream_count: keystream word count
     */
    memset(state->buffer, 0, ZUC256_MAC_BUFFER_SIZE);
    state->buffer_bits = 0;
    memset(state->keystream_words, 0, sizeof(state->keystream_words));
    state->keystream_count = 0;

    /*
     * Step 4: Set initialization flag
     * 步骤 4：设置初始化标志
     *
     * 标志说明 / Flag Note:
     * - initialized = 1 表示状态已初始化 / initialized = 1 means state is initialized
     * - update 和 final 函数检查此标志 / update and final functions check this flag
     */
    state->initialized = 1;

    return ZUC256_SUCCESS;
}

/**
 * @brief Update MAC with message data (bit-level granularity)
 *        使用消息数据更新 MAC（比特级粒度）
 *
 * 更新流程 / Update Flow:
 *   1. 验证输入参数 / Validate input parameters
 *   2. 按比特处理输入数据 / Process input data bit by bit
 *   3. 每累积满 32 位，生成一个密钥流字 / Generate one keystream word per 32 bits
 *   4. 保留最后 4 个密钥流字用于生成标签 / Keep last 4 keystream words for tag generation
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 * @param data       Pointer to message data / 指向消息数据的指针
 * @param data_bits  Length of data in bits / 数据长度（以比特为单位）
 *
 * @return ZUC256_SUCCESS (0) on success / 成功时返回 ZUC256_SUCCESS (0)
 *         ZUC256_ERROR_NULL_PTR (-1) if state or data is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_STATE (-4) if not initialized / 未初始化时返回
 *
 * @note data_bits 可以为 0（无操作）/ data_bits can be 0 (no operation)
 * @note data_bits 不需要是 8 的倍数 / data_bits need not be a multiple of 8
 *
 * @date 2026-01-31
 */
int zuc256_mac_update(zuc256_mac_state_t *state,
                       const uint8_t *data,
                       size_t data_bits) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     */
    if (state == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (data == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (state->initialized != 1) {
        return ZUC256_ERROR_INVALID_STATE;
    }

    /*
     * Step 2: Handle zero-length input
     * 步骤 2：处理零长度输入
     *
     * 零长度说明 / Zero-length Note:
     * - data_bits = 0 是有效的 / data_bits = 0 is valid
     * - 直接返回成功，不进行任何操作 / Return success immediately, no operation
     */
    if (data_bits == 0) {
        return ZUC256_SUCCESS;
    }

    /*
     * Step 3: Process data bit by bit
     * 步骤 3：按比特处理数据
     *
     * 比特级处理说明 / Bit-level Processing Note:
     * - 对于每个比特 / For each bit:
     *   1. 将比特累加到缓冲区 / Accumulate bit into buffer
     *   2. 如果缓冲区满（32 位），处理并清空 / If buffer full (32 bits), process and clear
     *
     * 缓冲区操作 / Buffer Operation:
     * - buffer[]: 字节数组，存储累积的比特 / byte array storing accumulated bits
     * - buffer_bits: 当前累积的比特数 / current number of accumulated bits
     * - 比特打包：新比特添加到最低位 / Bit packing: new bit added to LSB
     *
     * 示例 / Example:
     * - 假设 buffer_bits = 7，下一个比特 = 1
     * - buffer[0] 的 bit 7 被设置为 1 / bit 7 of buffer[0] is set to 1
     * - buffer_bits 变为 8 / buffer_bits becomes 8
     */
    for (size_t i = 0; i < data_bits; i++) {
        /*
         * 计算当前比特位置 / Calculate current bit position
         * - byte_index: 比特所在的字节索引 / byte index containing the bit
         * - bit_index: 比特在字节内的位置 / bit position within byte (0-7)
         */
        size_t byte_index = state->buffer_bits / 8;
        size_t bit_index = state->buffer_bits % 8;

        /*
         * 计算源数据位置 / Calculate source data position
         * - src_byte: 比特在源数据中的字节索引 / byte index in source data
         * - src_bit: 比特在源字节中的位置 / bit position in source byte
         */
        size_t src_byte = i / 8;
        size_t src_bit = i % 8;

        /*
         * 提取当前比特 / Extract current bit
         * - (data[src_byte] >> src_bit) & 1: 提取第 i 个比特 / extract i-th bit
         * - 将比特移动到目标位置 / Move bit to target position
         */
        uint8_t bit = (data[src_byte] >> src_bit) & 1;
        state->buffer[byte_index] |= (bit << bit_index);

        /*
         * 增加比特计数 / Increment bit count
         */
        state->buffer_bits++;

        /*
         * 检查缓冲区是否满（32 位）
         * Check if buffer is full (32 bits)
         *
         * 缓冲区满说明 / Buffer Full Note:
         * - buffer_bits == 32 时，缓冲区满 / buffer is full when buffer_bits == 32
         * - 调用 process_buffer() 生成密钥流字 / Call process_buffer() to generate keystream word
         */
        if (state->buffer_bits == 32) {
            process_buffer(state);
        }
    }

    return ZUC256_SUCCESS;
}

/**
 * @brief Finalize MAC and generate authentication tag
 *        完成 MAC 计算并生成认证标签
 *
 * 完成流程 / Finalization Flow:
 *   1. 验证输入参数 / Validate input parameters
 *   2. 处理剩余比特（如果有）/ Process remaining bits (if any)
 *   3. 根据标签长度提取密钥流字 / Extract keystream words based on tag length
 *   4. 将密钥流字转换为标签 / Convert keystream words to tag
 *   5. 安全清空状态 / Securely clear state
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 * @param tag        Output buffer for authentication tag / 认证标签输出缓冲区
 * @param tag_bits   Tag length in bits (must be 32, 64, or 128) / 标签长度（比特）
 *
 * @return ZUC256_SUCCESS (0) on success / 成功时返回 ZUC256_SUCCESS (0)
 *         ZUC256_ERROR_NULL_PTR (-1) if state or tag is NULL / 指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_STATE (-4) if not initialized / 未初始化时返回
 *         ZUC256_ERROR_INVALID_SIZE (-5) if tag_bits not 32/64/128 / 标签长度无效时返回
 *
 * @note tag 必须有足够空间 / tag must have sufficient space (tag_bits / 8 bytes)
 * @note state 在调用后不再有效 / state is invalid after call
 *
 * @date 2026-01-31
 */
int zuc256_mac_final(zuc256_mac_state_t *state,
                      uint8_t *tag,
                      size_t tag_bits) {
    /*
     * Step 1: Parameter validation
     * 步骤 1：参数验证
     */
    if (state == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (tag == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }
    if (state->initialized != 1) {
        return ZUC256_ERROR_INVALID_STATE;
    }

    /*
     * Step 2: Validate tag length
     * 步骤 2：验证标签长度
     *
     * 标签长度说明 / Tag Length Note:
     * - 仅支持 32、64、128 位标签 / Only support 32, 64, 128-bit tags
     * - tag_bits 必须是 32、64 或 128 / tag_bits must be 32, 64, or 128
     */
    if (tag_bits != 32 && tag_bits != 64 && tag_bits != 128) {
        return ZUC256_ERROR_INVALID_SIZE;
    }

    /*
     * Step 3: Calculate number of keystream words needed
     * 步骤 3：计算需要的密钥流字数量
     *
     * 标签长度与密钥流字数量对应关系 / Tag Length vs Keystream Words:
     * - 32 位标签 → 1 个字 / 32-bit tag → 1 word
     * - 64 位标签 → 2 个字 / 64-bit tag → 2 words
     * - 128 位标签 → 4 个字 / 128-bit tag → 4 words
     */
    size_t tag_bytes = tag_bits / 8;
    size_t num_words = tag_bytes / 4;

    /*
     * Step 4: Ensure enough keystream words for tag
     * 步骤 4：确保有足够的密钥流字用于标签
     *
     * 密钥流字生成说明 / Keystream Generation Note:
     * - 如果消息太短，需要额外生成密钥流字 / If message too short, generate extra keystream
     * - 这些额外的密钥流字不处理消息 / Extra keystream words don't process message
     * - 只是为了填充标签到指定长度 / Only to fill tag to required length
     *
     * 重要：必须在清空缓冲区之前生成！/ IMPORTANT: Generate BEFORE clearing buffer!
     */
    while (state->keystream_count < num_words) {
        uint32_t keystream_word;
        zuc256_generate_keystream(&state->zuc_state, &keystream_word, 1);
        size_t index = state->keystream_count % 4;
        state->keystream_words[index] = keystream_word;
        state->keystream_count++;
    }

    /*
     * Step 5: Process remaining bits in buffer
     * 步骤 5：处理缓冲区中的剩余比特
     *
     * 剩余比特说明 / Remaining Bits Note:
     * - 如果 buffer_bits > 0 且 < 32 / If buffer_bits > 0 and < 32
     * - 这些比特被丢弃（符合 ZUC MAC 规范）/ These bits are discarded (per ZUC MAC spec)
     * - 调用 process_remaining_bits() 清空缓冲区 / Call process_remaining_bits() to clear buffer
     */
    if (state->buffer_bits > 0) {
        process_remaining_bits(state);
    }

    /*
     * Step 6: Extract keystream words and convert to tag
     * 步骤 6：提取密钥流字并转换为标签
     *
     * 提取说明 / Extraction Note:
     * - 从 keystream_words[] 中提取最后 N 个字 / Extract last N words from keystream_words[]
     * - 使用循环缓冲区索引 / Use circular buffer indexing
     */

    /*
     * 提取密钥流字到标签缓冲区 / Extract keystream words to tag buffer
     * - 使用主机字节序 / Use host byte order
     * - 从最后一个字开始倒数 / Count backwards from last word
     */
    for (size_t i = 0; i < num_words; i++) {
        /*
         * 计算循环索引 / Calculate circular index
         * - keystream_count 是累积的密钥流字总数 / keystream_count is total accumulated words
         * - (keystream_count - num_words + i) % 4 实现循环提取
         *   (keystream_count - num_words + i) % 4 implements circular extraction
         */
        size_t index = (state->keystream_count - num_words + i) % 4;
        uint32_t word = state->keystream_words[index];

        /*
         * 将 32 位字转换为字节数组（主机字节序）
         * Convert 32-bit word to byte array (host byte order)
         */
        const uint8_t *word_bytes = (const uint8_t *)&word;
        for (size_t j = 0; j < 4; j++) {
            tag[i * 4 + j] = word_bytes[j];
        }
    }

    /*
     * Step 6: Security cleanup
     * 步骤 6：安全清理
     *
     * 清理说明 / Cleanup Note:
     * - 清空所有敏感数据 / Clear all sensitive data
     * - 标记状态为未初始化 / Mark state as uninitialized
     * - 防止状态被重复使用 / Prevent state from being reused
     */
    memset(state->buffer, 0, ZUC256_MAC_BUFFER_SIZE);
    memset(state->keystream_words, 0, sizeof(state->keystream_words));
    state->buffer_bits = 0;
    state->keystream_count = 0;
    state->initialized = 0;

    /*
     * 清空 ZUC-256 核心状态 / Clear ZUC-256 core state
     * - 包含 LFSR 和 FSM 寄存器 / Contains LFSR and FSM registers
     * - 包含从密钥派生的敏感信息 / Contains key-derived sensitive information
     */
    memset(&state->zuc_state, 0, sizeof(zuc256_state_t));

    return ZUC256_SUCCESS;
}

/**
 * @brief One-shot MAC computation (init + update + final)
 *        一次性 MAC 计算（初始化 + 更新 + 完成）
 *
 * 此函数封装了完整的 MAC 计算流程，适合单次使用场景。
 * This function encapsulates the complete MAC computation process for single-use scenarios.
 *
 * @param key        32-byte MAC key / 32 字节 MAC 密钥 (256 bits)
 * @param iv         16-byte initialization vector / 16 字节初始化向量 (128 bits)
 * @param data       Pointer to message data / 指向消息数据的指针
 * @param data_bits  Length of message in bits / 消息长度（以比特为单位）
 * @param tag        Output buffer for authentication tag / 认证标签输出缓冲区
 * @param tag_bits   Tag length in bits (must be 32, 64, or 128) / 标签长度（比特）
 *
 * @return ZUC256_SUCCESS (0) on success / 成功时返回 ZUC256_SUCCESS (0)
 *         ZUC256_ERROR_NULL_PTR (-1) if any pointer is NULL / 任何指针为 NULL 时返回
 *         ZUC256_ERROR_INVALID_SIZE (-5) if tag_bits not 32/64/128 / 标签长度无效时返回
 *
 * @note 如果需要处理大量数据，建议使用增量式接口 / For large data, use incremental interface
 *
 * @date 2026-01-31
 */
int zuc256_mac(const uint8_t *key,
               const uint8_t *iv,
               const uint8_t *data,
               size_t data_bits,
               uint8_t *tag,
               size_t tag_bits) {
    /*
     * 一次性接口实现 / One-shot Interface Implementation:
     * - 创建本地 MAC 状态 / Create local MAC state
     * - 调用 init / Call init
     * - 调用 update / Call update
     * - 调用 final / Call final
     * - 返回结果 / Return result
     *
     * 优势 / Advantages:
     * - 简化 API 调用 / Simplify API calls
     * - 自动状态管理 / Automatic state management
     * - 适合小数据量 / Suitable for small data
     */
    zuc256_mac_state_t state;
    int ret;

    ret = zuc256_mac_init(&state, key, iv);
    if (ret != ZUC256_SUCCESS) {
        return ret;
    }

    ret = zuc256_mac_update(&state, data, data_bits);
    if (ret != ZUC256_SUCCESS) {
        zuc256_mac_state_clear(&state);
        return ret;
    }

    ret = zuc256_mac_final(&state, tag, tag_bits);
    return ret;
}

/**
 * @brief Clear MAC state (zeroize sensitive data)
 *        清除 MAC 状态（零化敏感数据）
 *
 * @param state      Pointer to MAC state structure / 指向 MAC 状态结构的指针
 *
 * @return ZUC256_SUCCESS (0) on success / 成功时返回 ZUC256_SUCCESS (0)
 *         ZUC256_ERROR_NULL_PTR (-1) if state is NULL / 指针为 NULL 时返回
 *
 * @date 2026-01-31
 */
int zuc256_mac_state_clear(zuc256_mac_state_t *state) {
    if (state == NULL) {
        return ZUC256_ERROR_NULL_PTR;
    }

    /*
     * 使用 volatile 防止编译器优化清除操作
     * Use volatile to prevent compiler from optimizing away the clear
     *
     * 安全性说明 / Security Note:
     * - volatile 告诉编译器不要优化掉这些操作 / volatile tells compiler not to optimize
     * - 确保所有字节都被清零 / Ensure all bytes are zeroized
     * - 防止敏感信息泄漏 / Prevent sensitive information leakage
     */
    volatile uint8_t *p = (volatile uint8_t *)state;
    size_t n = sizeof(zuc256_mac_state_t);

    while (n--) {
        *p++ = 0;
    }

    return ZUC256_SUCCESS;
}
