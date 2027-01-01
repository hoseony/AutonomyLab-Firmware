# PWM

RP2350 hardware PWM.\
Files: `drivers/rp2350/pwm.c`, `pwm_helper.c`\
Example: `examples/pwm`

## Usage
Return values are not checked here for readability; check them in real code.
```c
rp_pwm_set_freq(2, 20000);                  // 20 kHz
rp_pwm_set_duty(2, 0.0f);                   // 0 %
rp_pwm_enable(2, true);
rp_gpio_set_function(2, RP_GPIO_FUNC_PWM);  // hand the pin to PWM

rp_pwm_set_duty(2, 50.0f);                  // 50 %
```

## API
| Function | | Returns |
|----------|-|---------|
| `rp_pwm_set_freq(pin, hz)` | Set frequency (9 Hz to 75 MHz) | `bool` |
| `rp_pwm_set_duty(pin, percent)` | Set duty, 0.0 to 100.0 | `bool` |
| `rp_pwm_get_duty(pin, &percent)` | Read current duty into `percent` | `bool` |
| `rp_pwm_enable(pin, on)` | Start/stop the pin's slice | `bool` |

What true and false mean:

| Function | true | false |
|----------|--------|---------|
| `rp_pwm_set_freq` | frequency set | invalid pin, or frequency out of range |
| `rp_pwm_set_duty` | duty set | invalid pin, or duty not 0 to 100 |
| `rp_pwm_get_duty` | `percent` holds the duty | invalid pin, or `NULL` pointer |
| `rp_pwm_enable` | slice started/stopped | invalid pin |

## Slices
Two neighbouring pins share one PWM slice (GP2 and GP3 are slice 1, channels A and B).
They **share the frequency**, but each has its own duty.

## Ramping (`pwm_helper.h`)
| Function | | Returns |
|----------|-|---------|
| `rp_pwm_ramp_step(current, target, rate, dt)` | Move at most `rate × dt` toward `target`. Pure math, non-blocking. Use this in tasks | `float`: the next duty |
| `rp_pwm_ramp_to(pin, target, rate)` | Ramp the pin to `target` at `rate` %/s. **Blocking** | `bool` |

`rp_pwm_ramp_to` returns `true` when the target is reached. It returns `false` on an invalid pin,
`rate` of 0 or less, or a target not 0 to 100.
