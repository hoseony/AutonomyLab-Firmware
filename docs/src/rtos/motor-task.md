# Motor Task

Drives one [MD30C](../drivers/md30c.md) from a FreeRTOS task.\
File: `examples/rtos/motor/main.c`\
Target: `ex_freertos_motor`

It is **open loop**: it sets the duty but does not measure the speed.

```
demo_task ──► mailbox ──► motor_task (10 ms) ──► MD30C
(CAN later)   (newest target)
```

## Sending a target
The target is a duty from **-100 to 100 %**. The sign is the direction.
```c
float target = -50.0f;                      // 50 % in reverse
xQueueOverwrite(mailbox_motor_target, &target);
```
The mailbox is a queue with one slot, so a new target replaces the old one.

## Every 10 ms
1. Take the new target, if there is one. Otherwise keep the last one.
2. Limit it to -100 to 100.
3. Move the duty one step toward the target (`rp_pwm_ramp_step`).
4. If that step would cross 0, stop at 0 first.
5. When leaving 0, set the direction. The MD30C driver only allows this at 0 %.
6. Set the speed.

So to go from 50 to -50, it ramps down to 0, changes direction, and ramps up again.

## Settings
| Name | Value | |
|------|-------|-|
| `MOTOR_PWM_PIN` | GP2 | |
| `MOTOR_DIR_PIN` | GP4 | |
| `MOTOR_PERIOD_MS` | 10 | Loop period |
| `MOTOR_RATE` | 20 %/s | 0 to 100 % takes 5 s |

Tasks:

| Task | Priority | Stack (words) |
|------|----------|---------------|
| `motor_task` | 3 | 256 |
| `demo_task` | 1 | 512 |

## Running it
`demo_task` sends 50, -50 and 0 %, 8 seconds apart, and repeats.
It prints over UART (GP0 and GP1), not USB.

Lift the wheels off the ground first. The motor starts as soon as the board has power.

## Notes
- **There is no command timeout.** If targets stop coming, the motor keeps running at the last one.
  This must be added before CAN controls the motor.
- Only `motor_task` may use the MD30C. Other tasks send a target instead.
- Don't use `printf` or blocking calls in `motor_task`. They delay the loop.
