#pragma once
/**
 * @file bch_code.h
 * @brief Implementation of (48,36) BCH code (shortened from (63,51) BCH code)
 *
 * This BCH code has parameters:
 * - n = 48 (code length in bits)
 * - k = 36 (message length in bits)
 * - t = 2  (error correction capability)
 *
 * The code is derived from the primitive BCH code over GF(2^6) with:
 * - Primitive polynomial: x^6 + x + 1 (0x43)
 * - Generator polynomial: g(x) = x^12 + x^10 + x^8 + x^5 + x^4 + x^3 + 1 (0x16A9)
 */

#ifndef BCH_CODE_H
#define BCH_CODE_H

#include <stdint.h>
#include <stddef.h>

 // BCH code parameters
#define BCH_N           48      // Code length in bits
#define BCH_K           36      // Message length in bits
#define BCH_T           2       // Error correction capability
#define BCH_N_BYTES     6       // BCH_N / 8 = 48/8 = 6 bytes
#define BCH_K_BYTES     5       // BCH_K / 8 = 36/8 = 4.5, need 5 bytes
                                 // (实际只用低36比特)

// 生成多项式系数 (从低位到高位)
// g(x) = x^12 + x^10 + x^8 + x^5 + x^4 + x^3 + 1
#define BCH_GEN_POLY    0x16A9  // 二进制: 1 0110 1010 1001

/**
 * @brief Encode a 36-bit message into a 48-bit BCH codeword
 *
 * @param[out] codeword Output buffer (至少 BCH_N_BYTES 字节)
 * @param[in]  message  Input message (至少 BCH_K_BYTES 字节，只用低36比特)
 */
void bch_encode(uint8_t* codeword, const uint8_t* message);

/**
 * @brief Decode a 48-bit received vector into a 36-bit message
 *
 * @param[out] message        Output message buffer
 * @param[in]  received       Received vector (可能有错误)
 * @param[out] errors_corrected 实际纠正的错误数量
 * @return int 0表示成功，-1表示解码失败
 */
int bch_decode(uint8_t* message, const uint8_t* received, int* errors_corrected);

/**
 * @brief 计算伴随式
 *
 * @param[in] received 接收向量
 * @param[out] syndromes 伴随式数组 (长度为 2*t)
 */
void bch_compute_syndromes(const uint8_t* received, uint8_t syndromes[4]);

/**
 * @brief 伯利坎普-梅西算法求错误位置多项式
 *
 * @param[in] syndromes 伴随式
 * @param[out] lambda 错误位置多项式系数
 * @return int 多项式的阶数
 */
int bch_berlekamp_massey(const uint8_t syndromes[4], uint8_t lambda[3]);

/**
 * @brief 钱搜索找到错误位置
 *
 * @param[in] lambda 错误位置多项式
 * @param[in] lambda_degree 多项式阶数
 * @param[out] error_positions 错误位置数组
 * @return int 找到的错误数量
 */
int bch_chien_search(const uint8_t lambda[3], int lambda_degree, int error_positions[2]);

/**
 * @brief 纠正接收向量中的错误
 *
 * @param[in,out] received 接收向量 (会被修改)
 * @param[in] error_positions 错误位置数组
 * @param[in] num_errors 错误数量
 */
void bch_correct_errors(uint8_t* received, const int error_positions[2], int num_errors);

#endif // BCH_CODE_H  