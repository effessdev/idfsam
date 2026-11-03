#include <driver/gpio.h>

void sam_init(gpio_num_t dac_pin);

// Speak a string
void sam_speak(const char *text, int volume);
