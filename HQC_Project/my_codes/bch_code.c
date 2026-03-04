/**
 * @file bch_code.c
 * @brief Implementation of (48,36) BCH code (shortened from (63,51) BCH code)
 */

#include "bch_code.h"
#include <string.h>
#include <stdio.h>

 // GF(2^6) 的域参数
#define GF_M           6
#define GF_SIZE        64       // 2^6
#define PRIMITIVE_POLY 0x43     // x^6 + x + 1

// GF(2^6) 的指数表和对数表
static const uint8_t gf_exp[GF_SIZE * 2] = {
    1, 2, 4, 8, 16, 32, 3, 6, 12, 24, 48, 35, 5, 10, 20, 40,
    19, 38, 15, 30, 60, 59, 53, 41, 17, 34, 7, 14, 28, 56, 51, 37,
    9, 18, 36, 11, 22, 44, 27, 54, 47, 31, 62, 63, 61, 57, 49, 33,
    1, 2, 4, 8, 16, 32, 3, 6, 12, 24, 48, 35, 5, 10, 20, 40,
    19, 38, 15, 30, 60, 59, 53, 41, 17, 34, 7, 14, 28, 56, 51, 37,
    9, 18, 36, 11, 22, 44, 27, 54, 47, 31, 62, 63, 61, 57, 49, 33
};

static const uint8_t gf_log[GF_SIZE] = {
    0, 0, 1, 6, 2, 12, 7, 26, 3, 32, 13, 35, 8, 48, 27, 18,
    4, 24, 33, 16, 14, 52, 36, 54, 9, 45, 49, 38, 28, 41, 19, 56,
    5, 21, 25, 11, 34, 15, 17, 55, 47, 23, 53, 37, 44, 50, 39, 42,
    29, 30, 40, 57, 20, 10, 57, 20, 10, 46, 22, 43, 31, 51, 58, 59
};

/**
 * GF(2^6) 乘法
 */
static uint8_t gf_mul(uint8_t a, uint8_t b) {
    if (a == 0 || b == 0) return 0;
    return gf_exp[gf_log[a] + gf_log[b]];
}

/**
 * GF(2^6) 加法 (其实就是异或)
 */
static uint8_t gf_add(uint8_t a, uint8_t b) {
    return a ^ b;
}

/**
 * 从字节数组中提取指定比特
 */
static int get_bit(const uint8_t* data, int pos) {
    return (data[pos / 8] >> (pos % 8)) & 1;
}

/**
 * 设置字节数组中的指定比特
 */
static void set_bit(uint8_t* data, int pos, int val) {
    if (val) {
        data[pos / 8] |= (1 << (pos % 8));
    }
    else {
        data[pos / 8] &= ~(1 << (pos % 8));
    }
}

/**
 * BCH编码 - 系统形式编码
 */
void bch_encode(uint8_t* codeword, const uint8_t* message) {
    uint8_t msg_bits[BCH_K];
    uint8_t parity[12] = { 0 };  // 校验位长度 = n - k = 12

    // 1. 提取消息的36个比特
    for (int i = 0; i < BCH_K; i++) {
        msg_bits[i] = get_bit(message, i) ? 1 : 0;
    }

    // 2. 用生成多项式计算校验位
    // 生成多项式 g(x) = x^12 + x^10 + x^8 + x^5 + x^4 + x^3 + 1
    // 对应的系数 (从低位到高位): 1, 0, 0, 0, 1, 1, 1, 0, 1, 0, 1, 0
    uint16_t gen = BCH_GEN_POLY;

    // 线性反馈移位寄存器实现编码
    uint16_t reg = 0;
    for (int i = 0; i < BCH_K; i++) {
        uint16_t feedback = (reg >> 11) & 1;
        reg = (reg << 1) | msg_bits[i];
        if (feedback) {
            reg ^= gen;
        }
    }

    // 3. 组合码字: 消息位(高36位) + 校验位(低12位)
    // 先放消息位
    for (int i = 0; i < BCH_K; i++) {
        set_bit(codeword, i, msg_bits[i]);
    }

    // 再放校验位 (reg 的低12位)
    for (int i = 0; i < 12; i++) {
        set_bit(codeword, BCH_K + i, (reg >> i) & 1);
    }
}

/**
 * 计算伴随式
 */
void bch_compute_syndromes(const uint8_t* received, uint8_t syndromes[4]) {
    // 对于 t=2 的BCH码，需要计算 2t = 4 个伴随式
    // S_j = r(α^j) for j = 1,2,3,4

    for (int j = 0; j < 4; j++) {
        uint8_t s = 0;
        uint8_t alpha = j + 1;  // α^(j+1)

        // 计算 r(α^(j+1))
        for (int i = 0; i < BCH_N; i++) {
            int bit = get_bit(received, i);
            if (bit) {
                s = gf_add(s, gf_exp[(i * (j + 1)) % 63]);
            }
        }
        syndromes[j] = s;
    }
}

/**
 * 伯利坎普-梅西算法
 */
int bch_berlekamp_massey(const uint8_t syndromes[4], uint8_t lambda[3]) {
    uint8_t b[3] = { 1, 0, 0 };
    uint8_t c[3] = { 1, 0, 0 };
    int L = 0;
    int m = 1;

    for (int n = 0; n < 4; n++) {
        // 计算不匹配值 d
        uint8_t d = syndromes[n];
        for (int i = 1; i <= L; i++) {
            d = gf_add(d, gf_mul(c[i], syndromes[n - i]));
        }

        if (d == 0) {
            m++;
        }
        else if (2 * L <= n) {
            // 需要更新多项式
            uint8_t t[3];
            memcpy(t, c, sizeof(t));

            // c(x) = c(x) + d * b(x) * x^m
            for (int i = 0; i < 3; i++) {
                if (i + m < 3) {
                    c[i + m] = gf_add(c[i + m], gf_mul(d, b[i]));
                }
            }

            L = n + 1 - L;
            for (int i = 0; i < 3; i++) {
                b[i] = t[i];
            }
            m = 1;
        }
        else {
            // 只更新 c(x)
            for (int i = 0; i < 3; i++) {
                if (i + m < 3) {
                    c[i + m] = gf_add(c[i + m], gf_mul(d, b[i]));
                }
            }
            m++;
        }
    }

    memcpy(lambda, c, sizeof(uint8_t) * 3);
    return L;
}

/**
 * 钱搜索
 */
int bch_chien_search(const uint8_t lambda[3], int lambda_degree, int error_positions[2]) {
    int num_errors = 0;

    for (int i = 0; i < BCH_N; i++) {
        uint8_t sum = 0;
        uint8_t alpha_i = gf_exp[i % 63];

        // 计算 λ(α^i)
        for (int j = 0; j <= lambda_degree; j++) {
            if (j == 0) {
                sum = gf_add(sum, lambda[0]);
            }
            else {
                sum = gf_add(sum, gf_mul(lambda[j], gf_exp[(i * j) % 63]));
            }
        }

        if (sum == 0) {
            error_positions[num_errors++] = i;
            if (num_errors >= 2) break;
        }
    }

    return num_errors;
}

/**
 * 纠正错误
 */
void bch_correct_errors(uint8_t* received, const int error_positions[2], int num_errors) {
    for (int i = 0; i < num_errors; i++) {
        int pos = error_positions[i];
        if (pos < BCH_N) {
            int bit = get_bit(received, pos);
            set_bit(received, pos, bit ^ 1);  // 翻转错误比特
        }
    }
}

/**
 * BCH解码
 */
int bch_decode(uint8_t* message, const uint8_t* received, int* errors_corrected) {
    uint8_t working[6];  // 48比特 = 6字节
    memcpy(working, received, BCH_N_BYTES);

    // 1. 计算伴随式
    uint8_t syndromes[4];
    bch_compute_syndromes(working, syndromes);

    // 如果伴随式全为0，说明没有错误
    int all_zero = 1;
    for (int i = 0; i < 4; i++) {
        if (syndromes[i] != 0) {
            all_zero = 0;
            break;
        }
    }

    if (all_zero) {
        // 无错误，直接提取消息
        for (int i = 0; i < BCH_K; i++) {
            set_bit(message, i, get_bit(working, i));
        }
        *errors_corrected = 0;
        return 0;
    }

    // 2. BM算法求错误位置多项式
    uint8_t lambda[3];
    int lambda_degree = bch_berlekamp_massey(syndromes, lambda);

    if (lambda_degree > 2) {
        // 错误太多，解码失败
        return -1;
    }

    // 3. 钱搜索找错误位置
    int error_positions[2];
    int num_errors = bch_chien_search(lambda, lambda_degree, error_positions);

    if (num_errors != lambda_degree) {
        return -1;  // 找到的错误数量不匹配
    }

    // 4. 纠正错误
    bch_correct_errors(working, error_positions, num_errors);

    // 5. 提取消息
    for (int i = 0; i < BCH_K; i++) {
        set_bit(message, i, get_bit(working, i));
    }

    *errors_corrected = num_errors;
    return 0;
} 