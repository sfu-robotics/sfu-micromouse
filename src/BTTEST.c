
#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/irq.h"

// Определение пинов для UART
#define UART_ID uart0
#define BAUD_RATE 9600      // Стандартная скорость HC-05 (если вы её не меняли)
#define UART_TX_PIN 0
#define UART_RX_PIN 1

// Функция-обертка для отправки отладочных строк по Bluetooth
void debug_printf(const char *format, ...) {
    char buffer[128];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    uart_puts(UART_ID, buffer); // Отправляем строку в UART
}

int main() {
    stdio_init_all(); // Инициализация стандартного ввода-вывода (USB)

    // Инициализация UART для работы с HC-05
    uart_init(UART_ID, BAUD_RATE);
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);

    // Небольшая задержка для инициализации модуля
    sleep_ms(1000);

    debug_printf("Система инициализирована. Режим отладки по Bluetooth активен!\r\n");

    while (true) {
        // Здесь код вашей микромыши: чтение датчиков, расчеты и т.д.

        // Пример отправки отладочных данных
        static int counter = 0;
        counter++;

        if (counter % 1000 == 0) {
            debug_printf("Tick: %d, Значение датчика X: %d\r\n", counter, counter % 100);
        }

        sleep_ms(10);
    }
}
