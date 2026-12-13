#include "pico/stdlib.h"
#include "hardware/gpio.h"

int main()
{
    gpio_init(25);
    gpio_set_dir(25, GPIO_OUT);

    while (1)
    {
        gpio_put(25, 1);
        sleep_ms(250);
        gpio_put(25, 0);
        sleep_ms(1000);
    }
}

