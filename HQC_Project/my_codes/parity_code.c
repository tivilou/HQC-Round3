/**
 * @file parity_code.c
 * @brief Implementation of (8,7) simple parity check code
 */

#include "parity_code.h"
#include <string.h>

 /**
  * 编码：消息(7比特) + 偶校验位
  * 校验位 = 消息比特的异或和
  */
void parity_encode(uint8_t* codeword, uint8_t message) {
    // 只取低7位
    message &= 0x7F;  // 0x7F = 01111111

    // 计算偶校验位：7个比特的异或和
    uint8_t parity = message;
    parity ^= (parity >> 1);
    parity ^= (parity >> 2);
    parity ^= (parity >> 4);
    parity &= 1;  // 只保留最低位

    // 码字 = 消息(高7位) + 校验位(最低位)
    *codeword = (message << 1) | parity;
}  

/**
 * 解码：先检查parity，如果正确直接提取消息
 * 如果parity错误，尝试多数表决纠正
 */
int parity_decode(uint8_t* message, const uint8_t* received) {
    uint8_t data = *received;

    // 提取消息位（高7位）和校验位（最低位）
    uint8_t msg_bits = data >> 1;
    uint8_t received_parity = data & 1;

    // 重新计算parity
    uint8_t calc_parity = msg_bits;
    calc_parity ^= (calc_parity >> 1);
    calc_parity ^= (calc_parity >> 2);
    calc_parity ^= (calc_parity >> 4);
    calc_parity &= 1;

    if (calc_parity == received_parity) {
        // parity正确，直接返回消息
        *message = msg_bits;
        return 0;
    }

    // parity错误，说明有奇数个比特错误
    // 对于(8,7)码，无法纠正，只能检测
    // 这里简单返回消息（但标记错误）
    *message = msg_bits;
    return -1;  // 检测到错误
}

/**
 * 检查parity是否正确
 */
int parity_check(const uint8_t* data) {
    uint8_t msg_bits = (*data) >> 1;
    uint8_t received_parity = (*data) & 1;

    uint8_t calc_parity = msg_bits;
    calc_parity ^= (calc_parity >> 1);
    calc_parity ^= (calc_parity >> 2);
    calc_parity ^= (calc_parity >> 4);
    calc_parity &= 1;

    return (calc_parity == received_parity) ? 1 : 0;
}  