#include "hal/dac_types.h"
#include <driver/gpio.h>

// "chan" stands for "channel".
// E.g., DAC_CHAN_0 corresponds to GPIO25.
void sam_init(dac_channel_t dac_chan);

// Speak a string
void sam_speak(const char *text, int volume);
