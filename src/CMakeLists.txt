add_executable(micromouse
  main.c
)

target_link_libraries(micromouse
  pico_stdlib
  # hardware_gpio
  # pico_multicore
)

pico_enable_stdio_usb(micromouse 1)   # Включаем USB
pico_enable_stdio_uart(micromouse 0)  # Отключаем UART
pico_add_extra_outputs(micromouse)
