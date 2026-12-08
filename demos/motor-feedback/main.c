/*
 * Motor Feedback Demo
 *
 * The EMS22A absolute encoder controls motor duty cycle, while the GBH38 relative encoder measures motor position and RPM.
 * Two FreeRTOS tasks separate sensor acquisition and serial communication from periodic motor control.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "pico/stdlib.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <inttypes.h>
#include <math.h>

#include "md30c.h"
#include "gbh38.h"
#include "ems22a.h"
#include "pwm_helper.h"

/* ---------- Configuration ---------- */

// MD30C motor driver
#define MOTOR_PWM_PIN 2
#define MOTOR_DIR_PIN 4

// GBH38 relative encoder
#define ENCODER_A_PIN 6
#define ENCODER_B_PIN 7

// EMS22A absolute encoder
#define ABS_CLK_PIN 10
#define ABS_CS_PIN  11
#define ABS_DO_PIN  12

#define PERIOD_MS       20       // Task period (ms)
#define MAX_DUTY        20.0f    // Maximum PWM duty (%)
#define RAMP_RATE       20.0f    // Duty percentage points per second
#define THROTTLE_RANGE  120.0f   // Full throttle displacement (degrees)
#define TIMEOUT_US      150000u  // Maximum sensor data age (us)

// Motor movement watchdog
#define NO_MOTION_DUTY       10.0f    // Minimum duty at which motion is expected (%)
#define NO_MOTION_TIMEOUT_US 1000000u // Maximum time without encoder movement (us)

// Task notification flags
#define CMD_START 1u
#define CMD_STOP  2u

/* ---------- Hardware and Shared Data ---------- */

static md30c_t motor;
static ems22a_t absolute_encoder;

// Faults remain latched until the controller is reset.
typedef enum {
    FAULT_NONE,
    FAULT_SENSOR,
    FAULT_NO_MOTION,
    FAULT_DRIVER
} fault_t;

// Latest encoder measurements
typedef struct {
    float angle, rpm;
    int32_t count;
    uint64_t timestamp;
    bool valid;
} sensor_t;

// Latest motor command and output state
typedef struct {
    float target, duty;
    bool enabled;
    fault_t fault;
} output_t;

// Single-element queues retain only the latest measurements and motor state rather than accumulating outdated data.
static QueueHandle_t sensor_mailbox, output_mailbox;
static TaskHandle_t motor_handle;

/* ---------- Sensor and Serial Task ---------- */

static void sensor_task(void *params) {
    (void)params;

    printf("e: enable/zero throttle, s: stop\n");
    printf("Fault codes: 0=none, 1=sensor, 2=no motion, 3=driver\n");
    printf("time,angle,count,rpm,target,duty,enabled,fault\n");

    int32_t previous = encoder_get_position();
    uint64_t last_sample_us = time_us_64();
    unsigned samples = 0;

    // Allow an initial sampling interval before calculating RPM.
    vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));

    for (;;) {
        // Nonblocking USB serial input. Process stop before performing potentially blocking encoder reads.
        int ch = getchar_timeout_us(0);

        if (ch == 's')
            xTaskNotify(motor_handle, CMD_STOP, eSetBits);

        // Measure relative encoder displacement over elapsed time.
        int32_t count = encoder_get_position();
        uint64_t now = time_us_64();
        uint64_t elapsed_us = now - last_sample_us;
        float dt = elapsed_us * 1e-6f;

        // Unsigned subtraction handles 32-bit counter rollover, and the result is converted to signed displacement.
        int64_t delta = (uint32_t)count - (uint32_t)previous;

        if (delta > INT32_MAX)
            delta -= INT64_C(4294967296);

        // RPM = revolutions / elapsed seconds * 60. Use actual elapsed time to account for variations in task timing.
        float rpm = dt > 0.0f
            ? 60.0f * delta / (ENCODER_COUNTS_PER_REV * dt)
            : 0.0f;

        previous = count;
        last_sample_us = now;

        // Read and validate the absolute encoder position.
        ems22a_reading_t reading = {0};
        bool valid = ems22a_read(&absolute_encoder, &reading)
                     && reading.valid;

        // Publish the latest sensor measurements to the motor task.
        sensor_t data = {
            .angle = valid
                ? ems22a_position_to_degrees(reading.position)
                : NAN,
            .rpm = rpm,
            .count = count,
            .timestamp = now,
            .valid = valid && elapsed_us > 0
                     && elapsed_us <= TIMEOUT_US
        };

        xQueueOverwrite(sensor_mailbox, &data);

        // Enable after publishing the latest measurements so the motor task calibrates using the current encoder angle.
        if (ch == 'e')
            xTaskNotify(motor_handle, CMD_START, eSetBits);

        // Print CSV telemetry approximately every 100 ms outside the motor task to avoid directly blocking motor control.
        output_t output;

        if (++samples % 5 == 0 &&
            xQueuePeek(output_mailbox, &output, 0) == pdPASS) {

            printf("%.3f,%.2f,%" PRId32 ",%.2f,%.2f,%.2f,%u,%u\n",
                   now * 1e-6,
                   data.angle,
                   count,
                   rpm,
                   output.target,
                   output.duty,
                   (unsigned)output.enabled,
                   (unsigned)output.fault);
        }

        vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
    }
}

/* ---------- Motor Task ---------- */

// This higher-priority task exclusively controls the MD30C after initialization, independently of sensor and serial delays.
static void motor_task(void *params) {
    (void)params;

    float neutral_angle = 0.0f;
    float duty = 0.0f;

    bool enabled = false;
    fault_t fault = FAULT_NONE;

    // Track the last observed encoder movement to detect a stalled motor or missing relative encoder pulses.
    int32_t previous_count = 0;
    uint64_t last_motion_us = time_us_64();

    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        // Maintain a periodic motor control schedule.
        xTaskDelayUntil(&wake, pdMS_TO_TICKS(PERIOD_MS));

        sensor_t data = {0};

        bool received =
            xQueuePeek(sensor_mailbox, &data, 0) == pdPASS;

        uint64_t now = time_us_64();

        // Verify that the sensor task is still publishing valid and recent measurements.
        bool sensor_ready = received
                            && data.valid
                            && now - data.timestamp <= TIMEOUT_US;

        // Receive start/stop notifications, prioritizing stop if both commands are pending.
        uint32_t command = 0;
        xTaskNotifyWait(0, UINT32_MAX, &command, 0);

        if (command & CMD_STOP) {
            enabled = false;
        } else if ((command & CMD_START) && !enabled &&
                   fault == FAULT_NONE && sensor_ready &&
                   duty == 0.0f && fabsf(data.rpm) < 3.0f) {

            // Calibrate the current absolute encoder angle as neutral while the motor is approximately stationary.
            neutral_angle = data.angle;
            enabled = true;
        }

        // Latch a fault if valid sensor measurements stop arriving during motor operation.
        if (enabled && !sensor_ready) {
            enabled = false;
            fault = FAULT_SENSOR;
        }

        // Reset the movement timer whenever the encoder moves or the motor is not expected to rotate.
        if (!enabled || duty < NO_MOTION_DUTY ||
            data.count != previous_count) {

            last_motion_us = now;

        } else if (now - last_motion_us >= NO_MOTION_TIMEOUT_US) {

            // Sustained duty without encoder movement may indicate a stalled motor, disconnected encoder, or mechanical failure.
            enabled = false;
            fault = FAULT_NO_MOTION;
        }

        previous_count = data.count;

        float target = 0.0f;

        if (enabled && sensor_ready) {
            // Calculate angular displacement relative to neutral, accounting for wraparound at the 0/360-degree boundary.
            float angle = data.angle - neutral_angle;

            if (angle >= 180.0f)
                angle -= 360.0f;

            if (angle < -180.0f)
                angle += 360.0f;

            // Disable the motor if the encoder moves outside the intended throttle range, allowing a 10-degree margin.
            if (angle < -10.0f || angle > THROTTLE_RANGE + 10.0f) {
                enabled = false;
            } else {
                // Linearly map angular displacement to PWM duty, from 0% at neutral to MAX_DUTY at full throttle.
                target = MAX_DUTY *
                    fminf(1.0f, fmaxf(0.0f, angle / THROTTLE_RANGE));

                // Reuse the PWM ramp helper to gradually approach the target duty rather than changing it abruptly.
                float next = rp_pwm_ramp_step(
                    duty, target, RAMP_RATE, PERIOD_MS / 1000.0f);

                // Update the stored duty only if the driver succeeds.
                if (md30c_set_speed(&motor, next)) {
                    duty = next;
                } else {
                    enabled = false;
                    fault = FAULT_DRIVER;
                }
            }
        } else {
            enabled = false;
        }

        // Bypass ramping and command zero duty when disabled or faulted, while keeping both tasks running for diagnostics.
        if (!enabled) {
            target = 0.0f;

            if (md30c_stop(&motor)) {
                duty = 0.0f;
            } else {
                duty = NAN;
                fault = FAULT_DRIVER;
            }
        }

        // Publish the latest motor state and fault code for serial telemetry.
        output_t output = {
            .target = target,
            .duty = duty,
            .enabled = enabled,
            .fault = fault
        };

        xQueueOverwrite(output_mailbox, &output);
    }
}

/* ---------- Main ---------- */

int main(void) {
    stdio_init_all();

    // Initialize the motor driver with zero duty and forward direction.
    if (!md30c_init(&motor, MOTOR_PWM_PIN, MOTOR_DIR_PIN) ||
        !md30c_stop(&motor) ||
        !md30c_set_direction(&motor, MD30C_FORWARD))
        panic("Motor initialization failed");

    // Initialize both encoder drivers.
    if (!encoder_init(ENCODER_A_PIN, ENCODER_B_PIN))
        panic("GBH38 initialization failed");

    if (!ems22a_init(&absolute_encoder,
                     ABS_CLK_PIN, ABS_CS_PIN, ABS_DO_PIN))
        panic("EMS22A initialization failed");

    // Create single-element mailboxes for inter-task communication.
    sensor_mailbox = xQueueCreate(1, sizeof(sensor_t));
    output_mailbox = xQueueCreate(1, sizeof(output_t));

    if (!sensor_mailbox || !output_mailbox)
        panic("Queue creation failed");

    // Motor control runs at higher priority than sensing and serial I/O.
    if (xTaskCreate(motor_task, "motor", 512, NULL, 2,
                    &motor_handle) != pdPASS ||
        xTaskCreate(sensor_task, "sensor", 512, NULL, 1,
                    NULL) != pdPASS)
        panic("Task creation failed");

    vTaskStartScheduler();

    // The scheduler should never return during normal operation.
    md30c_stop(&motor);
    panic("Scheduler failed");
}