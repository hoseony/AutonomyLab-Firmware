add_executable(ex_freertos_motor main.c)

target_link_libraries(ex_freertos_motor
	freertos
	pico_stdlib
	md30c
)



pico_add_extra_outputs(ex_freertos_motor)
