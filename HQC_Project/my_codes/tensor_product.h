#ifndef TENSOR_PRODUCT_H
#define TENSOR_PRODUCT_H

#include <stdint.h>

#define TENSOR_BCH_BLOCKS   48
#define TENSOR_OUTPUT_BYTES  48

void tensor_product_encode(uint8_t* output, uint8_t input);
int tensor_product_decode(uint8_t* output, const uint8_t* input);

#endif