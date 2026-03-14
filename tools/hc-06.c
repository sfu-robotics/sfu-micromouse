#include <pico/time.h>
#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"

// Настройки UART для Bluetooth модуля HC-06
#define UART_ID uart0      // Используем UART0
#define BAUD_RATE 9600     // Скорость обмена (стандарт для HC-06)
#define TX_PIN 0           // TX Raspberry Pi Pico -> RX HC-06
#define RX_PIN 1           // RX Raspberry Pi Pico <- TX HC-06
#define LED_PIN PICO_DEFAULT_LED_PIN  // Встроенный светодиод

int main() {
    // Инициализация стандартного ввода/вывода (USB)
    stdio_init_all();

    // Настройка встроенного светодиода
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 0);  // Начинаем с выключенным светодиодом

    // Настройка UART для связи с Bluetooth
    uart_init(UART_ID, BAUD_RATE);
    gpio_set_function(TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(RX_PIN, GPIO_FUNC_UART);

    // Ожидание открытия minicom
    sleep_ms(2000);

    // Приветственное сообщение и приглашение
    uart_puts(UART_ID, "\r\nREADY - 1:ON 0:OFF\r\n>");

    while(1) {
        // Проверяем, есть ли данные от Bluetooth
        if (uart_is_readable(UART_ID)) {
            char c = uart_getc(UART_ID);  // Читаем один символ

            // Обработка команд
            if (c == '1') {
                gpio_put(LED_PIN, 1);     // Включаем светодиод
                uart_puts(UART_ID, "\r\nON\r\n>");   // Подтверждение + приглашение
            }
            else if (c == '0') {
                gpio_put(LED_PIN, 0);     // Выключаем светодиод
                uart_puts(UART_ID, "\r\nOFF\r\n>");  // Подтверждение + приглашение
            }
            // Любые другие символы игнорируются
        }

        // Небольшая задержка для снижения нагрузки на процессор
        sleep_ms(10);
    }
}
