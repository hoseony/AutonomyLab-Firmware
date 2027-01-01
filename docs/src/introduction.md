# Introduction
This is a mono repo for Autonomy lab firmware team at The Cooper Union for the Advancement of Science and Art, for the 2027 IGVC AutoNav competition.

## Repository Structure
```
AutonomyLab-Firmware/
├── drivers/                    Hardware drivers
│   ├── rp2350/                 RP2350 peripheral drivers (GPIO, PWM, ...)
│   └── devices/                External part drivers, one folder per part
│       ├── md30c/              Cytron MD30C motor controller
│       ├── GBH38-8G1000BMP526/ CALT GHB38 incremental encoder
│       ├── EMS22A50/           Bourns EMS22A absolute encoder
│       └── mcp2518fd/          MCP2518FD CAN controller
├── rtos/                       FreeRTOS config and the `freertos` CMake target
├── lib/                        Hardware-independent code
├── examples/                   Small programs that test/demo a driver
│   └── rtos/                   FreeRTOS examples (blink, motor task)
├── external/                   Third-party code as git submodules (FreeRTOS-Kernel)
├── cmake/                      Shared CMake helpers (pico_sdk_import.cmake)
├── docs/                       This doc
└── .github/workflows/          CI and docs deployment
```

### `drivers/`
As the name suggests, put drivers here. Keep it baremetal.
- `rp2350/` : the chip's own peripherals (GPIO, PWM, UART, ...)
- `devices/` : for external parts. One folder per part, named by its part number.
- Name registers and fields as the datasheet does (this reduces confusion).
- Note datasheet section/page in comments where helpful.

### `rtos/`
FreeRTOS configuration (`FreeRTOSConfig.h`) and the `freertos` CMake target.

### `lib/`
Code that does not touch hardware. It should be able to compile on your machine (not pico) as well.

- If it needs registers -> drivers/
- Only used inside one specific driver -> keep it in that driver
- Shared between drivers or examples -> lib/

### `examples/`
Small programs that show a driver is working, one folder each. Use them to test a driver and document example usage of your driver.

### `external/`
Third-party code we don't modify, added as git submodules. Run `git submodule update --init --recursive` after cloning.

## Contributing
Please do not directly commit to `main`.

1. Pull `main` and create a branch. For example,
    ```bash
    git switch main && git pull
    git switch -c feature/pwm-driver
    ```
2. Commit your work to your branch.
3. Open a pull request into `main`.
4. Get someone else to review and approve.
5. Then merge it.

### Conventions
Some conventions has been specified to make potential future integration less painful. This was decided on October 16, 2026.

#### Branches
Use the following prefixes when creating a branch. Use-kebab-case-for-branch-names.

| Prefix      | Use this for |
|-------------|--------------------------|
| `feat/`     | New drivers or features  |
| `fix/`      | Bug fixes                |
| `docs/`     | Documentation only changes |


#### Code Style
- Format with `clang-format` using the `.clang-format` on the root.
- Use fixed-width integer types.
- Yes typedef for all the structs
- We are using snake_case
