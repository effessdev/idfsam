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
    ESP_LOGI(TAG, "Speaking Hello world...\n");

    sam_speak("Hello world", 25);
  }
}
