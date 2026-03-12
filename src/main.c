#include <pico/time.h>
#include <stdio.h>
#include "pico/stdlib.h"

int main() {
    stdio_init_all();
    while (true) {
        printf("Hello\n");
        sleep_ms(100);
    }
}
