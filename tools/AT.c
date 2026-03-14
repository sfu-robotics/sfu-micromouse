#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"

#define UART_ID uart0
#define BAUD_RATE 38400
#define TX_PIN 0
#define RX_PIN 1
#define TIMEOUT_MS 1000

const char msg[] = "Hello UART! 0123456789 ABCDEFGHIJKLMNOPQRSTUVWXYZ\r\n";

// Функция для чтения символа с таймаутом
bool uart_read_with_timeout(uart_inst_t *uart, char *c, uint32_t timeout_ms) {
    uint32_t start = to_ms_since_boot(get_absolute_time());

    while ((to_ms_since_boot(get_absolute_time()) - start) < timeout_ms) {
        if (uart_is_readable(uart)) {
            *c = uart_getc(uart);
            return true;
        }
        sleep_ms(1);
    }
    return false;
}

int main() {
    stdio_init_all();
    sleep_ms(2000); // Ждем подключения последовательного порта

    printf("\n--- UART Loopback Test ---\n");
    printf("Initializing UART at %d baud\n", BAUD_RATE);
    printf("TX: GPIO%d, RX: GPIO%d\n", TX_PIN, RX_PIN);
    printf("Message length: %d bytes\n", strlen(msg));
    printf("Ensure TX and RX are connected for loopback test!\n\n");

    // Инициализация UART
    uart_init(UART_ID, BAUD_RATE);
    gpio_set_function(TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(RX_PIN, GPIO_FUNC_UART);

    // Настройка формата (8 бит, 1 стоп-бит, без четности)
    uart_set_format(UART_ID, 8, 1, UART_PARITY_NONE);

    // Включение FIFO для надежности (опционально)
    uart_set_fifo_enabled(UART_ID, true);

    int test_count = 0;

    while (1) {
        test_count++;
        printf("\nTest #%d: ", test_count);

        // Очистка буфера перед тестом
        while (uart_is_readable(UART_ID)) {
            uart_getc(UART_ID);
        }

        int errors = 0;
        int received_bytes = 0;

        // Побайтовая отправка и прием
        for (int i = 0; i < strlen(msg); i++) {
            // Отправка байта
            uart_putc(UART_ID, msg[i]);

            // Ждем немного для завершения передачи
            sleep_us(500); // Увеличенная задержка

            // Прием с таймаутом
            char c;
            if (uart_read_with_timeout(UART_ID, &c, TIMEOUT_MS)) {
                putchar(c); // Выводим принятый символ
                received_bytes++;

                if (c != msg[i]) {
                    errors++;
                    printf("[ERR: expected '%c' got '%c' at pos %d]", msg[i], c, i);
                }
            } else {
                printf("[TIMEOUT at pos %d]", i);
                errors++;
                break;
            }
        }

        // Статистика теста
        if (errors == 0 && received_bytes == strlen(msg)) {
            printf(" - PASSED ✓ (Received %d/%d bytes)\n",
                   received_bytes, strlen(msg));
        } else {
            printf(" - FAILED ✗ (Errors: %d, Received: %d/%d bytes)\n",
                   errors, received_bytes, strlen(msg));
        }

        // Показываем статистику UART (опционально)
        printf("  UART RX FIFO level: %d\n", uart_is_readable(UART_ID));

        sleep_ms(2000); // Пауза между тестами
    }
}
