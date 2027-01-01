# MD30C Motor Driver

Cytron MD30C R2 brushed DC motor controller.\
Files: `drivers/devices/md30c/`\
Example: `examples/md30c` (blocking), `examples/rtos/motor` (FreeRTOS)\
[User Manual](https://docs.google.com/document/d/178uDa3dmoG0ZX859rWUOS2Xyafkd8hSsSET5-ZLXMYQ/view)

## Wiring
- Set the PWM source jumper (JP6) to **EXT PWM**.
- Input header (JP3), top to bottom:

| MD30C | Pico 2 |
|-------|--------|
| GND   | GND    |
| PWM   | any GPIO (example: GP2) |
| DIR   | any GPIO (example: GP4) |

3.3 V logic works. PWM runs at 20 kHz (the MD30C's max).

## Usage
Return values are not checked here for readability; check them in real code.
```c
static md30c_t motor;

md30c_init(&motor, 2, 4);                   // PWM pin, DIR pin; starts at 0 %
md30c_set_direction(&motor, MD30C_FORWARD); // only at 0 %
md30c_set_speed(&motor, 50.0f);             // 50 %
```

## API
| Function | | Returns |
|----------|-|---------|
| `md30c_init(motor, pwm_pin, dir_pin)` | Set up both pins, 20 kHz, 0 % | `bool` |
| `md30c_set_speed(motor, percent)` | Duty 0 to 100 | `bool` |
| `md30c_get_speed(motor, &percent)` | Read current duty into `percent` | `bool` |
| `md30c_set_direction(motor, dir)` | `MD30C_FORWARD` / `MD30C_REVERSE` | `bool` |
| `md30c_stop(motor)` | Speed to 0 immediately | `bool` |
| `md30c_ramp_speed(motor, target, rate)` | Ramp at `rate` %/s. **Blocking** | `bool` |
| `md30c_ramp_stop(motor, rate)` | Ramp to 0. **Blocking** | `bool` |

What true and false mean:

| Function | true | false |
|----------|--------|---------|
| `md30c_init` | both pins set up | same pin twice, or a pin above GP31 |
| `md30c_set_speed` | duty set | `percent` not 0 to 100 |
| `md30c_get_speed` | `percent` holds the duty | `NULL` pointer |
| `md30c_set_direction` | direction set | **speed is not 0**, or invalid `dir` |
| `md30c_stop` | duty is 0 | only the `NULL` case below |
| `md30c_ramp_speed` | target reached | target not 0 to 100, or `rate` of 0 or less |
| `md30c_ramp_stop` | speed reached 0 | `rate` of 0 or less |

All return `false` if `motor` is `NULL`.

## Notes
- Direction only changes at 0 % so the motor never gets reversed at speed.
  To reverse while running, ramp to 0 first (the [motor task](../rtos/motor-task.md) does this).
- Don't call the blocking ramp functions from a FreeRTOS task; use `rp_pwm_ramp_step` in a loop instead.
- PWM pin shares a slice with its neighbour, so don't use the neighbour pin for a different frequency.
