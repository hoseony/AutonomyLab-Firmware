# Manual encoder test
add_executable(ex_gbh38_manual
    manual_encoder_test.c
)

target_link_libraries(ex_gbh38_manual
    gbh38_driver
    pico_stdlib
)

pico_enable_stdio_usb(ex_gbh38_manual 1)
pico_enable_stdio_uart(ex_gbh38_manual 0)

pico_add_extra_outputs(ex_gbh38_manual)


# Synthetic quadrature test
add_executable(ex_gbh38_synthetic
    synthetic_quadrature_test.c
)

target_link_libraries(ex_gbh38_synthetic
    gbh38_driver
    pico_stdlib
)

pico_enable_stdio_usb(ex_gbh38_synthetic 1)
pico_enable_stdio_uart(ex_gbh38_synthetic 0)

pico_add_extra_outputs(ex_gbh38_synthetic)

# Dual encoder test
add_executable(ex_gbh38_dual
    dual_encoder_test.c
)

target_link_libraries(ex_gbh38_dual
    gbh38_driver
    pico_stdlib
)

pico_enable_stdio_usb(ex_gbh38_dual 1)
pico_enable_stdio_uart(ex_gbh38_dual 0)

pico_add_extra_outputs(ex_gbh38_dual)