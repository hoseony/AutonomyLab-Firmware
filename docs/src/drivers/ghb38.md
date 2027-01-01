# GHB38 Incremental Encoder

CALT GHB38 incremental encoder, used on the drive motors.\
Files: `drivers/devices/GBH38-8G1000BMP526/`\
Examples: `examples/gbh38`\
[Product page](https://caltsensor.com/product/blind-hollow-shaft-rotary-encoder-ghb38/)

1000 pulses per revolution, decoded 4x: **4000 counts per revolution**.
A PIO state machine does the counting, so it uses no CPU time.

## Wiring
| GHB38 | Pico 2 |
|-------|--------|
| A     | any GPIO (example: GP6) |
| B     | **the next GPIO** (example: GP7) |
| GND   | GND, shared with the encoder supply |

A can be GP0 to GP21, GP26 or GP27. A and B must be 3.3 V at the Pico: measure them before connecting.

## Usage
Return values are not checked here for readability; check them in real code.
```c
static gbh38_t encoder;                     // must start zeroed (static, or = {0})

encoder_init(&encoder, 6, 7);               // A, B

int32_t count = encoder_get_position(&encoder);
float rev     = encoder_get_revolutions(&encoder);
```

Speed from two readings taken `dt` seconds apart:
```c
float rpm = 60.0f * (count - previous) / (ENCODER_COUNTS_PER_REV * dt);
```

## API
| Function | | Returns |
|----------|-|---------|
| `encoder_init(enc, pin_a, pin_b)` | Claim a PIO state machine, start at 0 | `bool` |
| `encoder_get_position(enc)` | Position since zero | `int32_t`: signed count |
| `encoder_get_revolutions(enc)` | Position since zero | `float`: revolutions |
| `encoder_reset_position(enc)` | Make the current position zero | nothing |

`encoder_init` returns `true` when the encoder is counting. It returns `false` if:
- B is not the GPIO right after A, or A is not an allowed pin
- no PIO block is free
- `enc` is `NULL` or already initialized (or was not zeroed)

The other functions have no error return.

## Examples
| Target | |
|--------|-|
| `ex_gbh38_manual` | Turn the shaft by hand and watch the count |
| `ex_gbh38_dual` | Two encoders: GP6/GP7 and GP8/GP9 |
| `ex_gbh38_synthetic` | Tests the decoder with no encoder. Wire GP8 to GP6 and GP9 to GP7 |

They print over the Pico's own USB.

## Notes
- Call `encoder_init` before any other function, and check that it returned `true`.
- Each encoder uses its own PIO block. The RP2350 has 3, so 3 encoders is the limit.
- If the count goes down when it should go up, swap A and B. The left and right motors are mirrored,
  so their counts have opposite signs when driving forward.
