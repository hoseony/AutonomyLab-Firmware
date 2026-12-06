/*
 * ex_freertos_motor
 *
 * Drives one MD30C motor driver from a FreeRTOS task.
 *  - motor_task owns the MD30C: it should be the only code that touches its pins.
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "FreeRTOS.h"

/* ---------- Configuration ---------- */
#include "task.h"
#include "md30c.h"

#define MOTOR_PWM_PIN 2
#define MOTOR_DIR_PIN 4
#define MOTOR_PERIOD_MS 10

/* ---------- Motor Task ---------- */
static void motor_task(void *params) {
	md30c_t *motor = params;

	// Time of the alst wakeup
	TickType_t last_wake = xTaskGetTickCount();

	for (;;) {
    	md30c_set_speed(motor, 20.0f);

    	// sleeps until last wake + MOTOR_PERIOD_MS, then increment last_wake by MOTOR_PERIOD_MS
    	xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(MOTOR_PERIOD_MS));
	}
}

/* ---------- Error Loop ---------- */
static void fail_loop(void) {
    for (;;) {}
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
