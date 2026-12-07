add_executable(ex_freertos_motor_pi main.c)

target_link_libraries(ex_freertos_motor_pi
	freertos
	pico_stdlib
	md30c
    gbh38_driver
)

pico_enable_stdio_uart(ex_freertos_motor_pi 1) # printf -> uart0
pico_enable_stdio_uart(ex_freertos_motor_pi 0) # not usb serial

pico_add_extra_outputs(ex_freertos_motor_pi)
