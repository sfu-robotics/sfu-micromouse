#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"

#define UART_ID uart0
#define BAUD_RATE 9600  // HC-06 обычно 9600
#define TX_PIN 0        // Подключить к RX HC-06
#define RX_PIN 1        // Подключить к TX HC-06
#define LED_PIN PICO_DEFAULT_LED_PIN  // Встроенный светодиод

int main() {
    // Инициализация USB для отладки
    stdio_init_all();
    sleep_ms(2000);

    // Инициализация встроенного светодиода
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 0);  // Начинаем с выключенного

    // Инициализация UART для HC-06
    uart_init(UART_ID, BAUD_RATE);
    gpio_set_function(TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(RX_PIN, GPIO_FUNC_UART);

    // Ожидание подключения ноутбука
    uart_puts(UART_ID, "====READY!====\r\n");
    uart_puts(UART_ID, "- '1' - LED ON\r\n");
    uart_puts(UART_ID, "- 0 - LED OFF\r\n");

    char buffer[64];
    int pos = 0;

    // Приглашение
    uart_puts(UART_ID, "> ");

    while(1) {
        // Читаем данные из Bluetooth (HC-06)
        if (uart_is_readable(UART_ID)) {
            char c = uart_getc(UART_ID);

            // Обработка команд
            if (c == '1') {
                gpio_put(LED_PIN, 1);
                uart_puts(UART_ID, "\r\nLED ON\r\n");
            }
            else if (c == '0') {
                gpio_put(LED_PIN, 0);
                uart_puts(UART_ID, "\r\nLED OFF\r\n");
            }
            else if (c == '\r' || c == '\n') {
                // Игнорируем переводы строк
            }
            else {
                uart_puts(UART_ID, "\r\nUnknown command. Use 1 or 0\r\n");
            }

            // Приглашение
            uart_puts(UART_ID, "> ");
        }

        sleep_ms(10);
    }
}
