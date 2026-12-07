/*
 * ex_freertos_motor
 *
 * Drives one MD30C motor driver from a FreeRTOS task.
 *  - motor_task owns the MD30C: it should be the only code that touches its pins.
 */

#include "FreeRTOS.h"
#include "pico/stdlib.h"
#include "queue.h"
#include "task.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ---------- Encoder API ----------
 * (temporary) encoder api from feat/encoder branch
 * TODO: delete this block and #include "gbh38.h" one merged */
// #include "gbh38.h"
#define ENCODER_COUNTS_PER_REV 4000u

bool encoder_init(uint32_t pin_a, uint32_t pin_b);
int32_t encoder_get_position(void);
void encoder_reset_position(void);

#define ENC_A_PIN 6
#define ENC_B_PIN 7

/* --------------------------------- */
#include "md30c.h"
#include "pwm_helper.h"
/* ---------- Configuration ---------- */
#define MOTOR_PWM_PIN   2
#define MOTOR_DIR_PIN   4
#define MOTOR_PERIOD_MS 10
#define MOTOR_RATE      20.0f
/* ramp rate [%/s] this still needs to be
 * tested to see if this number is safe. */

/* ---------- Motor Task ---------- */

// mailbox: newest target duty [%] (-100..100), sign for direction
static QueueHandle_t mailbox_motor_target;

static void motor_task(void *params) {
    md30c_t *motor = params;

    float current  = 0.0f;                      // duty right now
    float target   = 50.0f;                     // target (hard coded for now)
    const float dt = MOTOR_PERIOD_MS / 1000.0f; // loop period

    // time of the last wakeup
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        // take the new motor target
        xQueueReceive(mailbox_motor_target, &target, 0);

        if (target > 100.0f) {
            target = 100.0f;
        }
        if (target < -100.0f) {
            target = -100.0f;
        }

        // move at most MOTOR_RATE * dt toward target
        float next = rp_pwm_ramp_step(current, target, MOTOR_RATE, dt);

        // avoid jumping across zero (it should stop at 0 for at least once before changing dir)
        if ((current > 0.0f && next < 0.0f) || (current < 0.0f && next > 0.0f)) {
            next = 0.0f;
        }

        // decide the direction
        if (current == 0.0f && next != 0.0f) {
            md30c_set_direction(motor, next < 0.0f ? MD30C_REVERSE : MD30C_FORWARD);
        }

        md30c_set_speed(motor, fabsf(next));
        current = next;

        // sleeps until last wake + MOTOR_PERIOD_MS, then increment last_wake by MOTOR_PERIOD_MS
        xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(MOTOR_PERIOD_MS));
    }
}

// This is an example that sends mail.
// Later, it should be replaced by commands from can.
static void demo_task(void *params) {
    const float targets[] = {50.0f, -50.0f, 0.0f};

    for (;;) {
        for (int i = 0; i < 3; i++) {
            printf("target %d %%\n", (int)targets[i]);
            xQueueOverwrite(mailbox_motor_target, &targets[i]);
            vTaskDelay(pdMS_TO_TICKS(8000));
        }
    }
}

/* ---------- Error Loop ---------- */
static void fail_loop(void) {
    for (;;) {
    }
}

/* ---------- Main ---------- */
int main(void) {
    stdio_init_all();

    static md30c_t motor;
    if (!md30c_init(&motor, MOTOR_PWM_PIN, MOTOR_DIR_PIN)) {
        printf("md30c init failed\n");
        fail_loop();
    }

    // create mailbox
    mailbox_motor_target = xQueueCreate(1, sizeof(float));
    // chose 256 and 3 as an arbitary stack and priority
    xTaskCreate(motor_task, "motor", 256, &motor, 3, NULL);
    xTaskCreate(demo_task, "demo", 512, NULL, 1, NULL);

    vTaskStartScheduler(); // start scheduler

    fail_loop();
}
