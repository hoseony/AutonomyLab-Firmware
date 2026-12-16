add_executable(lsm6dsox lsm6dsox.c)

pico_set_program_name(lsm6dsox "lsm6dsox")
pico_set_program_version(lsm6dsox "0.1")

# Output over USB (set uart to 1 and usb to 0 to use the debug probe's UART instead)
pico_enable_stdio_uart(lsm6dsox 0)
pico_enable_stdio_usb(lsm6dsox 1)

target_include_directories(lsm6dsox PRIVATE include)
target_link_libraries(lsm6dsox
    pico_stdlib
    hardware_spi
)

pico_add_extra_outputs(lsm6dsox)