/**
 * @file code.c
 * @brief Implementation of concatenated code with tensor product inner code
 */

#include "code.h"
#include "reed_solomon.h"
#include "parameters.h"
#include <stdint.h>
#include <string.h>
#ifdef VERBOSE
#include <stdio.h>
#include "vector.h"
#endif

 // 添加你的张量积码头文件
#include "C:/Users/扶光/Desktop/HQC-Round3/HQC_Project/my_codes/tensor_product.h"

// 为了清晰，定义一个宏来切换内码
// 设为1用原RM码，设为0用你的张量积码
#define USE_ORIGINAL_RM 0  // 0表示使用你的新内码

#if USE_ORIGINAL_RM
#include "reed_muller.h"
#endif

/**
 * @brief Encoding the message m to a code word em using the concatenated code
 *
 * First we encode the message using the Reed-Solomon code, then with the inner code we obtain
 * a concatenated code word.
 *
 * @param[out] em Pointer to an array that is the tensor code word
 * @param[in] m Pointer to an array that is the message
 */
void code_encode(uint64_t* em, const uint64_t* m) {
    uint64_t tmp[VEC_N1_SIZE_64] = { 0 };
    uint8_t* tmp_bytes = (uint8_t*)tmp;
    uint8_t* em_bytes = (uint8_t*)em;
   

    // 第一步：Reed-Solomon 编码（外码保持不变）
    reed_solomon_encode(tmp, m);

#if USE_ORIGINAL_RM
    // 原版：使用 Reed-Muller 内码
    reed_muller_encode(em, tmp);
#else
    // 你的新内码：张量积码
    // VEC_N1_SIZE_BYTES = PARAM_N1 = 46 字节
    // 对每个字节独立进行张量积编码
    for (int i = 0; i < VEC_N1_SIZE_BYTES; i++) {
        // tmp_bytes[i] 是RS编码后的第i个字节
        // em_bytes + i*TENSOR_OUTPUT_BYTES 是输出位置
        tensor_product_encode(em_bytes + i * TENSOR_OUTPUT_BYTES, tmp_bytes[i]);
    }
#endif

#ifdef VERBOSE
    printf("\n\nReed-Solomon code word: "); vect_print(tmp, VEC_N1_SIZE_BYTES);
    printf("\n\nConcatenated code word: "); vect_print(em, VEC_N1N2_SIZE_BYTES);
#endif
}

/**
 * @brief Decoding the code word em to a message m using the concatenated code
 *
 * @param[out] m Pointer to an array that is the message
 * @param[in] em Pointer to an array that is the code word
 */
void code_decode(uint64_t* m, const uint64_t* em) {
    uint64_t tmp[VEC_N1_SIZE_64] = { 0 };
    uint8_t* tmp_bytes = (uint8_t*)tmp;
    const uint8_t* em_bytes = (const uint8_t*)em;

#if USE_ORIGINAL_RM
    // 原版：使用 Reed-Muller 内码解码
    reed_muller_decode(tmp, em);
#else
    // 你的新内码：张量积码解码
    // 对每组张量积码进行解码，恢复RS码字
    for (int i = 0; i < VEC_N1_SIZE_BYTES; i++) {
        tensor_product_decode(&tmp_bytes[i], em_bytes + i * TENSOR_OUTPUT_BYTES);
    }
#endif

    // 第二步：Reed-Solomon 解码（外码保持不变）
    reed_solomon_decode(m, tmp);

#ifdef VERBOSE
    printf("\n\nInner code decoding result (the input for the Reed-Solomon decoding algorithm): ");
    vect_print(tmp, VEC_N1_SIZE_BYTES);
#endif
}