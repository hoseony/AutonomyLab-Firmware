# Build

All commands run from the repo root.

## First time
FreeRTOS is a submodule:
```sh
git submodule update --init --recursive
```

## Configure
Again after changing any `CMakeLists.txt`.
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```
Use `Debug`: `Release` turns off `assert()`.

## Build
Everything:
```sh
cmake --build build
```
One target:
```sh
cmake --build build --target <target>
```
Target names are in each example's `CMakeLists.txt` (`add_executable`).
Output: `build/examples/<folder>/<target>.elf`

## Flash
Needs Raspberry Pi's OpenOCD.
```sh
openocd -f interface/cmsis-dap.cfg -f target/rp2350.cfg -c "adapter speed 5000" -c "program build/examples/<folder>/<target>.elf verify reset exit"
```
