add_executable(demo_motor_feedback main.c)

target_link_libraries(demo_motor_feedback
    freertos
    pico_stdlib
    md30c
    gbh38_driver
    ems22a
)

pico_enable_stdio_usb(demo_motor_feedback 1)
pico_enable_stdio_uart(demo_motor_feedback 0)

pico_add_extra_outputs(demo_motor_feedback)