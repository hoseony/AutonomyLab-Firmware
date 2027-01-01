#include "FreeRTOS.h"
#include "gpio.h"
#include "pico/stdlib.h"
#include "stdbool.h"
#include "task.h"

const uint LED_PIN = PICO_DEFAULT_LED_PIN;

static void blink_task(void *param) {

    rp_gpio_set_function(LED_PIN, RP_GPIO_FUNC_SIO);
    rp_gpio_set_dir(LED_PIN, true);

    bool on = false;

    while (1) {
        on = !on;
        rp_gpio_write(LED_PIN, on);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

int main(void) {
    // create a task
    // task, pcName, stackDepth?, priority, CreatedTask
    if (xTaskCreate(blink_task, "blink", 256, NULL, 1, NULL) != pdPASS) {
        while (1) {
            ;
        }
    }

    // start scheduler
    vTaskStartScheduler();

    while (1) {
        ;
    }
}
