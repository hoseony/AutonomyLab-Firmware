// Dual GBH38 manual encoder test.
// Left encoder:  A -> GP6, B -> GP7.
// Right encoder: A -> GP8, B -> GP9.
//
// Serial commands:
// 'l' - Reset left encoder position.
// 'r' - Reset right encoder position.
// 'z' - Reset both encoder positions.

#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "pico/stdlib.h"
#include "gbh38.h"

#define LEFT_A_PIN  6u
#define LEFT_B_PIN  7u
#define RIGHT_A_PIN 8u
#define RIGHT_B_PIN 9u

int main(void) {
    gbh38_t left_encoder = {0};
    gbh38_t right_encoder = {0};

    stdio_init_all();
    sleep_ms(2000);

    printf("\nGBH38 dual encoder test\n");

    // Initialize left encoder.
    if (!encoder_init(&left_encoder, LEFT_A_PIN, LEFT_B_PIN)) {
        printf("ERROR: Left encoder initialization failed.\n");
        while (true) { sleep_ms(1000); }
    }

    // Initialize right encoder.
    if (!encoder_init(&right_encoder, RIGHT_A_PIN, RIGHT_B_PIN)) {
        printf("ERROR: Right encoder initialization failed.\n");
        while (true) { sleep_ms(1000); }
    }

    // Report allocated hardware resources.
    printf("Left:  PIO%u, SM%u, offset=%u\n",
           pio_get_index(left_encoder.pio),
           left_encoder.sm,
           left_encoder.offset);

    printf("Right: PIO%u, SM%u, offset=%u\n",
           pio_get_index(right_encoder.pio),
           right_encoder.sm,
           right_encoder.offset);

    printf("Both encoders initialized.\n");
    printf("Send l to zero left, r to zero right, z to zero both.\n");

    while (true) {
        int ch = getchar_timeout_us(0);

        if (ch == 'l' || ch == 'L') {
            encoder_reset_position(&left_encoder);
            printf("Left encoder reset.\n");
        }
        else if (ch == 'r' || ch == 'R') {
            encoder_reset_position(&right_encoder);
            printf("Right encoder reset.\n");
        }
        else if (ch == 'z' || ch == 'Z') {
            encoder_reset_position(&left_encoder);
            encoder_reset_position(&right_encoder);
            printf("Both encoders reset.\n");
        }

        int32_t left_count =
            encoder_get_position(&left_encoder);

        int32_t right_count =
            encoder_get_position(&right_encoder);

        float left_rev =
            (float)left_count / ENCODER_COUNTS_PER_REV;

        float right_rev =
            (float)right_count / ENCODER_COUNTS_PER_REV;

        printf("L: %" PRId32 " counts, %.4f rev | "
               "R: %" PRId32 " counts, %.4f rev\n",
               left_count, (double)left_rev,
               right_count, (double)right_rev);

        fflush(stdout);
        sleep_ms(250);
    }
}