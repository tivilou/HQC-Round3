#pragma once
/**
 * @file parity_code.h
 * @brief Implementation of (8,7) simple parity check code
 *
 * This code adds one parity bit to 7 message bits:
 * - n = 8 (code length in bits)
 * - k = 7 (message length in bits)
 * - Encoding: message + parity bit (even parity)
 * - Decoding: majority vote or parity check
 */

#ifndef PARITY_CODE_H
#define PARITY_CODE_H

#include <stdint.h>

#define PARITY_N        8   // 码长 8 比特
#define PARITY_K        7   // 信息位 7 比特
#define PARITY_N_BYTES  1   // 8比特 = 1字节
#define PARITY_K_BYTES  1   // 7比特也用1字节（高位不用）

 /**
  * @brief Encode a 7-bit message into an 8-bit parity codeword
  *
  * @param[out] codeword Output buffer (1 byte)
  * @param[in]  message  Input message (低7位有效)
  */
void parity_encode(uint8_t* codeword, uint8_t message);  

/**
 * @brief Decode an 8-bit received vector into a 7-bit message
 *
 * @param[out] message Output message
 * @param[in]  received Received vector (可能有错误)
 * @return int 0表示成功，-1表示检测到不可纠正错误
 */
int parity_decode(uint8_t* message, const uint8_t* received);

/**
 * @brief Check if parity is correct
 *
 * @param[in] data 8-bit codeword
 * @return int 1表示parity正确，0表示错误
 */
int parity_check(const uint8_t* data);

#endif // PARITY_CODE_H