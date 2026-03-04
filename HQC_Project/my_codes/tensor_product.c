#include "tensor_product.h"
#include <string.h>

void tensor_product_encode(uint8_t* output, uint8_t input) {
    uint8_t bch_codeword[6] = { 0 };
    uint8_t message_bits[5] = { 0 };

    message_bits[0] = input;
    message_bits[1] = 0;
    message_bits[2] = 0;
    message_bits[3] = 0;
    message_bits[4] = 0;

    bch_encode(bch_codeword, message_bits);

    for (int i = 0; i < 48; i++) {
        int bit = (bch_codeword[i / 8] >> (i % 8)) & 1;
        uint8_t parity_msg = bit ? 0x7F : 0x00;
        uint8_t parity_codeword;

        extern void parity_encode(uint8_t * codeword, uint8_t message);
        parity_encode(&parity_codeword, parity_msg);
        output[i] = parity_codeword;
    }
}

int tensor_product_decode(uint8_t* output, const uint8_t* input) {
    uint8_t bch_received[6] = { 0 };

    for (int i = 0; i < 48; i++) {
        uint8_t parity_msg;
        extern int parity_decode(uint8_t * message, const uint8_t * received);
        parity_decode(&parity_msg, &input[i]);

        int ones = 0;
        for (int b = 0; b < 7; b++) {
            ones += (parity_msg >> b) & 1;
        }
        int bit = (ones >= 4) ? 1 : 0;

        if (bit) {
            bch_received[i / 8] |= (1 << (i % 8));
        }
    } 

    uint8_t message[5] = { 0 };
    int errors_corrected;
    extern int bch_decode(uint8_t * message, const uint8_t * received, int* errors_corrected);
    int bch_result = bch_decode(message, bch_received, &errors_corrected);

    if (bch_result == -1) {
        return -1;
    }

    *output = message[0];
    return 0;
}