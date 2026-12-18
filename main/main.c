#include "FreeRTOSConfig.h"
#include "button_gpio.h"
#include "driver/dac_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "idfsam.h"
#include "iot_button.h"
#include <stdbool.h>
#include <stdio.h>

const char *TAG = "MAIN";

static bool is_talking = false;

static void on_single_click(void *arg, void *usr_data) {
  if (is_talking) {
    ESP_LOGI(TAG, "Already talking. Skipped.");
    return;
  }

  is_talking = true;
  sam_speak("Click", 50);
  is_talking = false;
}

void app_main(void) {
  sam_init(DAC_CHAN_0);

  const button_config_t btn_cfg = {
      .long_press_time = 2000,
      .short_press_time = 50,
  };
  const button_gpio_config_t gpio_cfg = {
      .gpio_num = GPIO_NUM_23,
      .active_level = 0, // 0 = active-low (button to GND)
      .disable_pull =
          false, // use internal pull-up/down when supported
  };

  button_handle_t btn = NULL;
  ESP_ERROR_CHECK(
      iot_button_new_gpio_device(&btn_cfg, &gpio_cfg, &btn));
  ESP_ERROR_CHECK(iot_button_register_cb(
      btn, BUTTON_SINGLE_CLICK, NULL, on_single_click, NULL));
}
