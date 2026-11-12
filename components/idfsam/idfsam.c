#include "idfsam.h"
#include "audio_player.h"
#include "esp_log.h"
#include "hal/dac_types.h"
#include "sam/reciter.h"
#include "sam/sam.h"
#include <ctype.h>
#include <string.h>

static const char *TAG = "IDFSAM";

void sam_init(dac_channel_t dac_chan) { audio_player_init(dac_chan); }

void sam_speak(const char *text, int volume) {
  if (text == NULL || text[0] == '\0') {
    ESP_LOGW(TAG, "sam_speak called with empty text");
    return;
  }

  if (volume < 0) {
    volume = 0;
  } else if (volume > 100) {
    volume = 100;
  }

  char input[256];
  size_t len = strlen(text);
  if (len >= sizeof(input) - 2) {
    len = sizeof(input) - 3;
  }

  for (size_t i = 0; i < len; ++i) {
    input[i] = (char)toupper((unsigned char)text[i]);
  }
  input[len] = '[';
  input[len + 1] = '\0';

  if (!TextToPhonemes((unsigned char *)input)) {
    ESP_LOGE(TAG, "SAM text-to-phoneme conversion failed for: %s", text);
    return;
  }

  SetInput(input);
  SetSpeed(72);
  SetPitch(64);
  SetMouth(128);
  SetThroat(128);

  if (!SAMMain()) {
    ESP_LOGE(TAG, "SAM synthesis failed for: %s", text);
    return;
  }

  char *audio_data = GetBuffer();
  int audio_len = GetBufferLength() / 50;
  if (audio_data == NULL || audio_len <= 0) {
    ESP_LOGE(TAG, "SAM produced no audio for: %s", text);
    return;
  }

  ESP_LOGI(TAG, "Playing synthesized SAM output (%d bytes, %d%% volume)",
           audio_len, volume);
  audio_player_play((const uint8_t *)audio_data,
                    (const uint8_t *)audio_data + audio_len, (uint8_t)volume);
}
