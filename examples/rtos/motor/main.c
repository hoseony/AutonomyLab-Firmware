/*
 * ex_freertos_motor
 *
 * Drives one MD30C motor driver from a FreeRTOS task.
 *  - motor_task owns the MD30C: it should be the only code that touches its pins.
 */

#include "FreeRTOS.h"
#include "pico/stdlib.h"
#include "task.h"
#include <stdio.h>

#include "md30c.h"
#include "pwm_helper.h"

#include <math.h>

/* ---------- Configuration ---------- */
#define MOTOR_PWM_PIN   2
#define MOTOR_DIR_PIN   4
#define MOTOR_PERIOD_MS 10
#define MOTOR_RATE                                                                                 \
    20.0f // ramp rate [%/s]
          // this still needs to be tested to see
          // if this number is safe.

/* ---------- Motor Task ---------- */
static void motor_task(void *params) {
    md30c_t *motor = params;

    float current  = 0.0f;                      // duty right now
    float target   = 50.0f;                     // target (hard coded for now)
    const float dt = MOTOR_PERIOD_MS / 1000.0f; // loop period

    // time of the last wakeup
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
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

    // chose 256 and 3 as an arbitary stack and priority
    xTaskCreate(motor_task, "motor", 256, &motor, 3, NULL);
    // start scheduler
    vTaskStartScheduler();

    fail_loop();
}
