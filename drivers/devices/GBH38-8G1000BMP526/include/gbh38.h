
#ifndef GBH38_H
#define GBH38_H

#include <stdint.h>
#include <stdbool.h>
#include "hardware/pio.h"

typedef struct {
    PIO pio;
    uint sm;
    uint offset;
    bool initialized;
    uint32_t zero_offset;
} gbh38_t;

// 1000 PPR encoder, 4x quadrature decoding
#define ENCODER_COUNTS_PER_REV 4000u

bool encoder_init(gbh38_t *encoder, uint32_t pin_a, uint32_t pin_b);

int32_t encoder_get_position(gbh38_t *encoder);

void encoder_reset_position(gbh38_t *encoder);

float encoder_get_revolutions(gbh38_t *encoder);

#endif
