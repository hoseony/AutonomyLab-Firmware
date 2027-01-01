# EMS22A Absolute Encoder

Bourns EMS22A absolute encoder, used for steering.\
Files: `drivers/devices/EMS22A50/`\
Example: `examples/ems22a`\
[Datasheet](https://www.bourns.com/pdfs/EMS22A.pdf)

10-bit absolute position: **1024 positions per revolution**, known at power-up (no homing).
Read over a 3-wire serial interface, clocked by a PIO state machine.

## Wiring
Our part is the **5 V** version (EMS22A**5**0). Pin numbers are printed on the back, above the pins.

| Pin | EMS22A | Pico 2 |
|-----|--------|--------|
| 1   | DI     | GND |
| 2   | CLK    | any GPIO (example: GP2) |
| 3   | GND    | GND |
| 4   | DO     | any GPIO (example: GP4), **through a voltage divider** |
| 5   | VCC    | 5 V (VBUS) |
| 6   | CS     | any GPIO (example: GP3) |

DO outputs about 5 V, so divide it down to 3.3 V:
```
DO ──[10 kΩ]──┬── GPIO
              │
           [20 kΩ]
              │
             GND
```

If the raw word is always `0x0000`, check that the connector is not reversed.

Each reading is 16 bits: 10 position bits, 5 status bits, 1 parity bit.
The protocol and status bits are described in `drivers/devices/EMS22A50/ems22a.md`.

## Usage
Return values are not checked here for readability; check them in real code.
```c
static ems22a_t encoder;                    // must start zeroed (static, or = {0})

ems22a_init(&encoder, 2, 3, 4);             // CLK, CS, DO

uint16_t pos;
ems22a_read_position(&encoder, &pos);       // 0 to 1023
float deg = ems22a_position_to_degrees(pos);
```

## API
| Function | | Returns |
|----------|-|---------|
| `ems22a_init(enc, clk, cs, do)` | Claim a PIO state machine, set up pins | `bool` |
| `ems22a_deinit(enc)` | Release the PIO and pins | nothing |
| `ems22a_read_position(enc, &pos)` | Read position (0 to 1023) into `pos` | `bool` |
| `ems22a_read(enc, &reading)` | Full reading: position, status, parity, valid | `bool` |
| `ems22a_read_raw(enc, &raw)` | Raw 16-bit word, not checked | `bool` |
| `ems22a_decode(raw, &reading)` | Decode a raw word | `bool` |
| `ems22a_position_to_degrees(pos)` | Convert position to degrees | `float`: degrees |

What true and false mean:

| Function | true | false |
|----------|--------|---------|
| `ems22a_init` | encoder ready | same pin twice, a pin above GP31, no free PIO, or already initialized |
| `ems22a_read_position` | `pos` holds a valid position | invalid reading, or not initialized |
| `ems22a_read` | `reading` is valid | invalid reading, or not initialized |
| `ems22a_read_raw` | `raw` holds the word, **even if it is a bad reading** | not initialized |
| `ems22a_decode` | `reading` is valid | invalid reading |

All return `false` on a `NULL` pointer. "Invalid reading" is explained in the notes.

## Notes
- A reading is **valid** only if parity passes, OCF = 1, COF = 0, and LIN = 0.
  `ems22a_read_position` returns `false` otherwise; don't use the value.
- The struct must be zeroed before `ems22a_init`, or init may fail.
- Reads are blocking but short (16 clock pulses).
