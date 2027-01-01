# System Architecture

The drive node is an RP2350 (Pico 2) between the compute node and the drivetrain.
It takes motion commands over CAN, drives two MD30C motor controllers, and reads the wheel encoders.

```
   Compute node
        │ CAN
        ▼
 ┌──────────── RP2350 drive node ────────────┐
 │                                           │
 │  CAN task (planned)                       │
 │      │ mailbox                            │
 │      ▼                                    │
 │  motor task (10 ms) ── PWM/DIR ───────────┼──► MD30C ──► motor
 │      ▲                                    │                │
 │      └──── PIO (planned) ◄────────────────┼──── encoder ◄──┘
 │                                           │
 └───────────────────────────────────────────┘
```
