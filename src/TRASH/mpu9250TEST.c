#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

// Адрес MPU9250 (обычно 0x68 или 0x69)
#define MPU9250_ADDR 0x68
// Пин для I2C (можно изменить под ваше подключение)
#define I2C_PORT i2c0
#define PIN_SDA 4
#define PIN_SCL 5

// Регистр WHO_AM_I в MPU9250
#define WHO_AM_I_REG 0x75
// Ожидаемое значение из регистра WHO_AM_I
#define EXPECTED_ID 0x71

int main() {
    // Инициализация stdio для вывода в консоль
    stdio_init_all();
    sleep_ms(2000); // Ждем подключения консоли:

    printf("MPU9250 Scanner starting...\n");

    // Инициализация I2C
    i2c_init(I2C_PORT, 100 * 1000); // 100 kHz

    // Настройка пинов I2C
    gpio_set_function(PIN_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_SDA);
    gpio_pull_up(PIN_SCL);

    printf("Scanning I2C devices...\n");

    // Сканирование I2C устройств
    for (int addr = 0; addr < 128; addr++) {
        uint8_t rxdata;
        int ret = i2c_read_blocking(I2C_PORT, addr, &rxdata, 1, false);
        if (ret >= 0) {
            printf("Device found at address 0x%02X\n", addr);
        }
    }

    // Проверка конкретно MPU9250
    printf("\nChecking MPU9250 at address 0x%02X...\n", MPU9250_ADDR);

    uint8_t reg = WHO_AM_I_REG;
    uint8_t chip_id;

    // Чтение регистра WHO_AM_I
    int ret = i2c_write_blocking(I2C_PORT, MPU9250_ADDR, &reg, 1, true);
    if (ret >= 0) {
        ret = i2c_read_blocking(I2C_PORT, MPU9250_ADDR, &chip_id, 1, false);
        if (ret >= 0) {
            printf("WHO_AM_I register value: 0x%02X\n", chip_id);

            if (chip_id == EXPECTED_ID) {
                printf("SUCCESS: MPU9250 detected correctly!\n");
            } else if (chip_id == 0x00 || chip_id == 0xFF) {
                printf("ERROR: Device not responding correctly\n");
            } else {
                printf("WARNING: Unexpected ID. Might be MPU6500 (0x70) or other variant\n");
            }
        } else {
            printf("ERROR: Failed to read from MPU9250\n");
        }
    } else {
        printf("ERROR: MPU9250 not found at address 0x%02X\n", MPU9250_ADDR);
        printf("Check wiring and try address 0x69 if AD0 pin is high\n");
    }

    // Бесконечный цикл с периодической проверкой
    while (1) {
        sleep_ms(1000);

        // Можно добавить повторную проверку или чтение других данных
        uint8_t data[2];
        if (i2c_write_blocking(I2C_PORT, MPU9250_ADDR, &reg, 1, true) >= 0) {
            if (i2c_read_blocking(I2C_PORT, MPU9250_ADDR, &chip_id, 1, false) >= 0) {
                printf("MPU9250 OK (ID: 0x%02X)\n", chip_id);
            }
        }
    }

    return 0;
}
