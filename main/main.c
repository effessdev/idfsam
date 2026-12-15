#include "driver/dac_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "idfsam.h"
#include <stdio.h>

const char *TAG = "MAIN";

void app_main(void) {
  sam_init(DAC_CHAN_0);

  while (1) {
    sam_speak("10 percent volume", 10);
    sam_speak("50 volume", 50);
    sam_speak("60 volume", 60);
    sam_speak("70 volume", 70);
    sam_speak("80 volume", 80);
    sam_speak("full volume", 90);
  }
}
