# Adding buttons

you do not have to wire up everything manually. Use Espressif's `espressif/button` component from the ESP Component Registry—it handles debouncing, timers, active-low/high pulls, power-saving modes, and event callbacks (single click, double click, long press, repeat).

```bash
idf.py add-dependency "espressif/button=*"
```

## Example usage

```c
#include "esp_log.h"
#include "iot_button.h"
#include "button_gpio.h"

static const char *TAG = "BTN";

static void on_single_click(void *arg, void *usr_data) {
    ESP_LOGI(TAG, "Button single click");
}

void app_main(void) {
    const button_config_t btn_cfg = {
        .long_press_time = 2000,
        .short_press_time = 50,
    };
    const button_gpio_config_t gpio_cfg = {
        .gpio_num = GPIO_NUM_9,
        .active_level = 0,       // 0 = active-low (button to GND)
        .disable_pull = false,   // use internal pull-up/down when supported
    };

    button_handle_t btn = NULL;
    ESP_ERROR_CHECK(iot_button_new_gpio_device(&btn_cfg, &gpio_cfg, &btn));
    ESP_ERROR_CHECK(iot_button_register_cb(btn, BUTTON_SINGLE_CLICK, NULL, on_single_click, NULL));
}
```
