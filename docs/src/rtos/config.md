# Configuration

FreeRTOS runs each job (motor control, CAN, ...) as its own task.\
Files: `rtos/`\
The kernel is a submodule in `external/FreeRTOS-Kernel`; see [Build](../build.md) to download it.\
Example: `examples/rtos/blink`

## Settings
These are in `rtos/FreeRTOSConfig.h`:

| Setting | Value | |
|---------|-------|-|
| `configTICK_RATE_HZ` | 1000 | 1 tick = 1 ms |
| `configMAX_PRIORITIES` | 32 | 0 (lowest) to 31 (highest) |
| `configUSE_PREEMPTION` | 1 | A higher-priority task interrupts a lower one |
| `configTOTAL_HEAP_SIZE` | 128 KB | Shared by all tasks and queues |
| `configMINIMAL_STACK_SIZE` | 256 | In **words**: 256 = 1 KB |
| `configENABLE_FPU` | 1 | Tasks can use `float` |
| `configASSERT` | `assert()` | Prints the error and stops. Debug builds only |

## Adding a task
In the program's `CMakeLists.txt`, link `freertos`:
```cmake
target_link_libraries(my_program
    freertos
    pico_stdlib
)
```

Then:
```c
#include "FreeRTOS.h"                       // always before task.h and queue.h
#include "task.h"

static void my_task(void *params) {
    (void)params;

    for (;;) {                              // a task must never return
        // work
        vTaskDelay(pdMS_TO_TICKS(100));     // let other tasks run
    }
}

int main(void) {
    // function, name, stack (words), parameter, priority, handle
    if (xTaskCreate(my_task, "my task", 256, NULL, 1, NULL) != pdPASS) {
        for (;;) {
        }
    }

    vTaskStartScheduler();                  // does not return
}
```

## Notes
- **Check the return values.** `xTaskCreate` returns `pdPASS`, and `xQueueCreate` returns `NULL` on
  failure. They fail when the heap is full.
- **Use `vTaskDelay`, not a busy loop.** A task that never waits blocks every task below its priority.
- **Objects passed to a task must be `static`**, not local variables in `main`. The scheduler reuses
  `main`'s stack.
- **`printf` needs a bigger stack.** Use 512 words for a task that prints.
- Stack overflow checking is off. To see how much stack a task has left, use
  `uxTaskGetStackHighWaterMark(NULL)` inside it.
