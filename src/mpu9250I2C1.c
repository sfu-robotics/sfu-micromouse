#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

// Адреса устройств
#define MPU9250_ADDR 0x68     // Основной адрес MPU6500 (акселерометр/гироскоп)
#define AK8963_ADDR  0x0C     // Адрес магнитометра

// Пины I2C
#define I2C_PORT i2c0
#define PIN_SDA 4
#define PIN_SCL 5

// Регистры MPU9250 (MPU6500)
#define WHO_AM_I_MPU9250 0x75
#define ACCEL_XOUT_H     0x3B
#define GYRO_XOUT_H      0x43
#define PWR_MGMT_1       0x6B

// Регистры магнитометра AK8963
#define AK8963_WIA       0x00  // WHO_AM_I
#define AK8963_HXL       0x03  // Данные магнитометра
#define AK8963_CNTL1     0x0A  // Регистр управления
#define AK8963_ASAX      0x10  // Калибровочные значения

// Ожидаемые ID
#define MPU9250_EXPECTED_ID 0x71
#define MPU6500_EXPECTED_ID 0x70
#define AK8963_EXPECTED_ID  0x48

// Структура для хранения калибровочных значений
typedef struct {
    float mag_scale[3];
} mag_calib_t;

// Функция инициализации MPU9250
bool mpu9250_init() {
    uint8_t buf[2];

    // Проверка ID MPU9250/MPU6500
    buf[0] = WHO_AM_I_MPU9250;
    if (i2c_write_blocking(I2C_PORT, MPU9250_ADDR, buf, 1, true) < 0) {
        printf("Failed to write to MPU9250\n");
        return false;
    }

    if (i2c_read_blocking(I2C_PORT, MPU9250_ADDR, buf, 1, false) < 0) {
        printf("Failed to read from MPU9250\n");
        return false;
    }

    printf("MPU9250 ID: 0x%02X - %s\n", buf[0],
           buf[0] == MPU9250_EXPECTED_ID ? "MPU9250" :
           buf[0] == MPU6500_EXPECTED_ID ? "MPU6500" : "Unknown");

    // Выход из спящего режима
    buf[0] = PWR_MGMT_1;
    buf[1] = 0x00;  // Включение всех датчиков
    if (i2c_write_blocking(I2C_PORT, MPU9250_ADDR, buf, 2, false) < 0) {
        printf("Failed to wake up MPU9250\n");
        return false;
    }

    sleep_ms(100);
    return true;
}

// Функция инициализации магнитометра AK8963
bool ak8963_init(mag_calib_t *calib) {
    uint8_t buf[3];

    // Проверка ID магнитометра
    buf[0] = AK8963_WIA;
    if (i2c_write_blocking(I2C_PORT, AK8963_ADDR, buf, 1, true) < 0) {
        printf("Failed to write to AK8963\n");
        return false;
    }

    if (i2c_read_blocking(I2C_PORT, AK8963_ADDR, buf, 1, false) < 0) {
        printf("Failed to read from AK8963\n");
        return false;
    }

    printf("AK8963 ID: 0x%02X - %s\n", buf[0],
           buf[0] == AK8963_EXPECTED_ID ? "OK" : "Not found");

    if (buf[0] != AK8963_EXPECTED_ID) {
        return false;
    }

    // Чтение калибровочных значений
    buf[0] = AK8963_ASAX;
    if (i2c_write_blocking(I2C_PORT, AK8963_ADDR, buf, 1, true) < 0) {
        return false;
    }

    if (i2c_read_blocking(I2C_PORT, AK8963_ADDR, buf, 3, false) < 0) {
        return false;
    }

    // Расчет калибровочных коэффициентов
    for (int i = 0; i < 3; i++) {
        calib->mag_scale[i] = ((float)buf[i] - 128) / 256.0f + 1.0f;
    }

    printf("Mag calibration: %.3f, %.3f, %.3f\n",
           calib->mag_scale[0], calib->mag_scale[1], calib->mag_scale[2]);

    // Включение магнитометра в режиме непрерывного измерения 100Hz
    buf[0] = AK8963_CNTL1;
    buf[1] = 0x16;  // 16-bit, continuous mode 2 (100Hz)
    if (i2c_write_blocking(I2C_PORT, AK8963_ADDR, buf, 2, false) < 0) {
        return false;
    }

    sleep_ms(10);
    return true;
}

// Функция чтения акселерометра
bool read_accel(int16_t *ax, int16_t *ay, int16_t *az) {
    uint8_t buf[6];
    uint8_t reg = ACCEL_XOUT_H;

    if (i2c_write_blocking(I2C_PORT, MPU9250_ADDR, &reg, 1, true) < 0) {
        return false;
    }

    if (i2c_read_blocking(I2C_PORT, MPU9250_ADDR, buf, 6, false) < 0) {
        return false;
    }

    *ax = (int16_t)(buf[0] << 8 | buf[1]);
    *ay = (int16_t)(buf[2] << 8 | buf[3]);
    *az = (int16_t)(buf[4] << 8 | buf[5]);

    return true;
}

// Функция чтения гироскопа
bool read_gyro(int16_t *gx, int16_t *gy, int16_t *gz) {
    uint8_t buf[6];
    uint8_t reg = GYRO_XOUT_H;

    if (i2c_write_blocking(I2C_PORT, MPU9250_ADDR, &reg, 1, true) < 0) {
        return false;
    }

    if (i2c_read_blocking(I2C_PORT, MPU9250_ADDR, buf, 6, false) < 0) {
        return false;
    }

    *gx = (int16_t)(buf[0] << 8 | buf[1]);
    *gy = (int16_t)(buf[2] << 8 | buf[3]);
    *gz = (int16_t)(buf[4] << 8 | buf[5]);

    return true;
}

// Функция чтения магнитометра
bool read_mag(int16_t *mx, int16_t *my, int16_t *mz, mag_calib_t *calib) {
    uint8_t buf[7];
    uint8_t reg = AK8963_HXL;

    if (i2c_write_blocking(I2C_PORT, AK8963_ADDR, &reg, 1, true) < 0) {
        return false;
    }

    if (i2c_read_blocking(I2C_PORT, AK8963_ADDR, buf, 7, false) < 0) {
        return false;
    }

    // Проверка флага переполнения
    if (buf[6] & 0x08) {
        return false;  // Переполнение данных
    }

    // Чтение и калибровка данных магнитометра
    *mx = (int16_t)(buf[1] << 8 | buf[0]);
    *my = (int16_t)(buf[3] << 8 | buf[2]);
    *mz = (int16_t)(buf[5] << 8 | buf[4]);

    // Применение калибровки
    if (calib) {
        *mx = (int16_t)(*mx * calib->mag_scale[0]);
        *my = (int16_t)(*my * calib->mag_scale[1]);
        *mz = (int16_t)(*mz * calib->mag_scale[2]);
    }

    return true;
}

int main() {
    stdio_init_all();
    sleep_ms(2000);

    printf("\n=== MPU9250 Full Test ===\n");

    // Инициализация I2C
    i2c_init(I2C_PORT, 400 * 1000); // 400 kHz для лучшей производительности
    gpio_set_function(PIN_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_SDA);
    gpio_pull_up(PIN_SCL);

    printf("I2C initialized\n");

    // Сканирование I2C устройств
    printf("\nScanning I2C bus...\n");
    for (int addr = 0; addr < 128; addr++) {
        uint8_t rxdata;
        int ret = i2c_read_blocking(I2C_PORT, addr, &rxdata, 1, false);
        if (ret >= 0) {
            printf("  Device at 0x%02X\n", addr);
        }
    }

    // Инициализация датчиков
    printf("\nInitializing sensors...\n");

    if (!mpu9250_init()) {
        printf("Failed to initialize MPU9250!\n");
        return 1;
    }

    mag_calib_t mag_calib = {0};
    if (!ak8963_init(&mag_calib)) {
        printf("Warning: AK8963 not found, continuing without magnetometer\n");
    }

    printf("\n=== Reading sensor data ===\n");
    printf("Format: Accel[mg], Gyro[mdps], Mag[mG]\n\n");

    // Калибровочные коэффициенты
    const float accel_scale = 16384.0f; // Для ±2g
    const float gyro_scale = 131.0f;    // Для ±250 dps

    while (1) {
        int16_t ax, ay, az, gx, gy, gz, mx, my, mz;

        // Чтение акселерометра
        if (read_accel(&ax, &ay, &az)) {
            printf("Accel: %8.2f %8.2f %8.2f mg | ",
                   ax / accel_scale * 1000.0f,
                   ay / accel_scale * 1000.0f,
                   az / accel_scale * 1000.0f);
        } else {
            printf("Accel: ERROR                | ");
        }

        // Чтение гироскопа
        if (read_gyro(&gx, &gy, &gz)) {
            printf("Gyro: %8.2f %8.2f %8.2f mdps | ",
                   gx / gyro_scale * 1000.0f,
                   gy / gyro_scale * 1000.0f,
                   gz / gyro_scale * 1000.0f);
        } else {
            printf("Gyro: ERROR                 | ");
        }

        // Чтение магнитометра
        if (read_mag(&mx, &my, &mz, &mag_calib)) {
            printf("Mag: %6.1f %6.1f %6.1f mG",
                   mx * 0.15f,  // Преобразование в миллигауссы для 16-bit режима
                   my * 0.15f,
                   mz * 0.15f);
        } else {
            printf("Mag: N/A");
        }

        printf("\n");
        sleep_ms(500);
    }

    return 0;
}
