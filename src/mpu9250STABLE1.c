/**
 * MPU-9250 ДИАГНОСТИКА (РАБОТАЕТ) + БЕСКОНЕЧНЫЙ ЦИКЛ
 * ЭТО ТОЧНАЯ КОПИЯ КОДА, КОТОРЫЙ ВЫ УЖЕ ЗАПУСКАЛИ И РАБОТАЛ!
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"

#define SDA_PIN 4
#define SCL_PIN 5

void i2c_delay() { sleep_us(5); }

void scl_high() { gpio_put(SCL_PIN, 1); i2c_delay(); }
void scl_low() { gpio_put(SCL_PIN, 0); i2c_delay(); }
void sda_high() { gpio_put(SDA_PIN, 1); i2c_delay(); }
void sda_low() { gpio_put(SDA_PIN, 0); i2c_delay(); }

void i2c_start() {
    sda_high();
    scl_high();
    sda_low();
    scl_low();
}

void i2c_stop() {
    sda_low();
    scl_high();
    sda_high();
}

bool i2c_write_byte(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        if (byte & 0x80) sda_high(); else sda_low();
        byte <<= 1;
        scl_high();
        scl_low();
    }

    gpio_set_dir(SDA_PIN, GPIO_IN);
    gpio_pull_up(SDA_PIN);
    scl_high();
    bool ack = !gpio_get(SDA_PIN);
    scl_low();
    gpio_set_dir(SDA_PIN, GPIO_OUT);

    return ack;
}

uint8_t i2c_read_byte(bool send_ack) {
    uint8_t byte = 0;
    gpio_set_dir(SDA_PIN, GPIO_IN);
    gpio_pull_up(SDA_PIN);

    for (int i = 0; i < 8; i++) {
        byte <<= 1;
        scl_high();
        if (gpio_get(SDA_PIN)) byte |= 1;
        scl_low();
    }

    gpio_set_dir(SDA_PIN, GPIO_OUT);
    if (send_ack) sda_low(); else sda_high();
    scl_high();
    scl_low();
    sda_high();

    return byte;
}

bool mpu_read_reg(uint8_t reg, uint8_t *data) {
    i2c_start();
    if (!i2c_write_byte(0x68 << 1)) { i2c_stop(); return false; }
    if (!i2c_write_byte(reg)) { i2c_stop(); return false; }
    i2c_start();
    if (!i2c_write_byte((0x68 << 1) | 1)) { i2c_stop(); return false; }
    *data = i2c_read_byte(false);
    i2c_stop();
    return true;
}

bool mpu_write_reg(uint8_t reg, uint8_t value) {
    i2c_start();
    if (!i2c_write_byte(0x68 << 1)) { i2c_stop(); return false; }
    if (!i2c_write_byte(reg)) { i2c_stop(); return false; }
    if (!i2c_write_byte(value)) { i2c_stop(); return false; }
    i2c_stop();
    return true;
}

bool mpu_read_regs(uint8_t start_reg, uint8_t *data, uint8_t count) {
    i2c_start();
    if (!i2c_write_byte(0x68 << 1)) { i2c_stop(); return false; }
    if (!i2c_write_byte(start_reg)) { i2c_stop(); return false; }
    i2c_start();
    if (!i2c_write_byte((0x68 << 1) | 1)) { i2c_stop(); return false; }
    for (uint8_t i = 0; i < count; i++) {
        data[i] = i2c_read_byte(i < (count - 1));
    }
    i2c_stop();
    return true;
}

int main() {
    stdio_init_all();
    sleep_ms(3000);

    printf("\n====================================\n");
    printf("  MPU-9250 ДИАГНОСТИКА + ЦИКЛ\n");
    printf("====================================\n\n");

    // Настройка пинов
    gpio_init(SDA_PIN);
    gpio_init(SCL_PIN);
    gpio_set_dir(SDA_PIN, GPIO_OUT);
    gpio_set_dir(SCL_PIN, GPIO_OUT);
    gpio_put(SDA_PIN, 1);
    gpio_put(SCL_PIN, 1);

    // Читаем WHO_AM_I
    uint8_t whoami = 0;
    if (!mpu_read_reg(0x75, &whoami)) {
        printf("❌ Ошибка чтения WHO_AM_I\n");
        printf("Проверьте подключение и резисторы\n");
        while(1) sleep_ms(1000);
    }

    printf("✅ WHO_AM_I = 0x%02X\n", whoami);

    // Читаем PWR_MGMT_1
    uint8_t pwr = 0;
    mpu_read_reg(0x6B, &pwr);
    printf("✅ PWR_MGMT_1 = 0x%02X\n", pwr);

    // Читаем PWR_MGMT_2
    uint8_t pwr2 = 0;
    mpu_read_reg(0x6C, &pwr2);
    printf("✅ PWR_MGMT_2 = 0x%02X\n", pwr2);

    printf("\n=== БЕСКОНЕЧНОЕ ЧТЕНИЕ ДАННЫХ ===\n");

    uint8_t data[14];
    int count = 0;

    while (1) {
        if (mpu_read_regs(0x3B, data, 14)) {
            int16_t ax = (data[0] << 8) | data[1];
            int16_t ay = (data[2] << 8) | data[3];
            int16_t az = (data[4] << 8) | data[5];
            int16_t temp = (data[6] << 8) | data[7];
            int16_t gx = (data[8] << 8) | data[9];
            int16_t gy = (data[10] << 8) | data[11];
            int16_t gz = (data[12] << 8) | data[13];

            printf("%d | A=%6d %6d %6d | G=%6d %6d %6d | T=%d\n",
                   ++count, ax, ay, az, gx, gy, gz, temp);
        } else {
            printf("❌ Ошибка чтения\n");
        }

        sleep_ms(500);
    }

    return 0;
}
