# Initialization
cmake_minimum_required(VERSION 3.22)

set(PICO_BOARD pico2)
set(PICO_PLATFORM rp2350)

# Include Pico SDK
include(cmake/pico_sdk_import.cmake)

project(AutonomyLabFirmware LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialize Pico SDK
pico_sdk_init()

# Include FreeRTOS
include(external/FreeRTOS-Kernel/portable/ThirdParty/GCC/RP2350_ARM_NTZ/FreeRTOS_Kernel_import.cmake)

# Drivers
add_subdirectory(drivers/rp2350)
add_subdirectory(drivers/devices/md30c)
add_subdirectory(drivers/devices/mcp2518fd)
add_subdirectory(drivers/devices/GBH38-8G1000BMP526)
add_subdirectory(drivers/devices/EMS22A50)

# FreeRTOS
add_subdirectory(rtos)

# Bare-metal examples
add_subdirectory(examples/pwm)
add_subdirectory(examples/md30c)
add_subdirectory(examples/can_hello)
add_subdirectory(examples/can_ping_pong)
add_subdirectory(examples/ems22a)
add_subdirectory(examples/gbh38)

# FreeRTOS examples
add_subdirectory(examples/rtos/blink)
add_subdirectory(examples/rtos/motor)

# Demos
add_subdirectory(demos/motor-feedback)
