#include "audio_player.h"
#include "driver/dac_continuous.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

static const char *TAG = "AUDIO_PLAYER";

static dac_continuous_handle_t s_dac_handle = NULL;
static bool s_is_initialized = false;

#define AUDIO_SAMPLE_RATE_HZ 20000
#define AUDIO_VOLUME_MAX_PERCENT 100
#define AUDIO_SCALE_CHUNK_BYTES 1024

#define SPEAKER_RESISTANCE_OHM 8
#define SPEAKER_WATT 0.5
// Voltage amplification factor (15.85 or 24db for PAM8403)
#define V_AMP_FACTOR 15.85
// Maximum DAC output voltage (3.3V for ESP32)
#define MAX_DAC_OUTPUT_V 3.3

static void scale_for_max_voltage_safety(uint8_t *chunk,
                                         size_t chunk_len) {
  // calculate the scaling factor
  // P = V^2/R => V = \sqrt{PR}
  double max_safe_out_voltage =
      sqrt(SPEAKER_WATT * SPEAKER_RESISTANCE_OHM);
  double max_safe_in_voltage = max_safe_out_voltage / V_AMP_FACTOR;
  double safe_scale_factor = max_safe_in_voltage / MAX_DAC_OUTPUT_V;

  if (safe_scale_factor >= 1) {
    return;
  }

  // scale each value
  for (size_t i = 0; i < chunk_len; i++) {
    double scaled =
        (((double)chunk[i] - 128) * safe_scale_factor) + 128;
    // Skipping clamping since we are scaling down, not up
    chunk[i] = (uint8_t)scaled;
  }
}

void audio_player_init(dac_channel_t dac_chan) {
  if (s_is_initialized) {
    return;
  }

  dac_continuous_config_t dac_cfg = {
      .chan_mask = (dac_channel_mask_t)(1 << dac_chan),
      .desc_num = 4,
      .buf_size = 2048,
      .freq_hz = AUDIO_SAMPLE_RATE_HZ,
      .offset = 0,
      .clk_src = DAC_DIGI_CLK_SRC_DEFAULT,
      .chan_mode = DAC_CHANNEL_MODE_SIMUL,
  };

  ESP_ERROR_CHECK(
      dac_continuous_new_channels(&dac_cfg, &s_dac_handle));
  ESP_ERROR_CHECK(dac_continuous_enable(s_dac_handle));

  s_is_initialized = true;
}

// Scales 8-bit unsigned PCM samples (centered on 128) by
// volume_percent.
static void scale_samples_for_volume(const uint8_t *src, uint8_t *dst,
                                     size_t len,
                                     uint8_t volume_percent) {
  for (size_t i = 0; i < len; i++) {
    int centered = (int)src[i] - 128;
    dst[i] = (uint8_t)(128 + (centered * volume_percent) / 100);
  }
}

void audio_player_play(const uint8_t *audio_data_start,
                       const uint8_t *audio_data_end,
                       uint8_t volume_percent) {
  if (!s_is_initialized) {
    // No implicit fallback to a default volume: without an explicit
    // audio_player_init(volume_percent) call we don't know a safe
    // level, so refuse to play rather than risk driving the speaker
    // too hard.
    ESP_LOGE(TAG,
             "audio_player_play() called before audio_player_init(); "
             "refusing to play");
    return;
  }

  if (volume_percent > AUDIO_VOLUME_MAX_PERCENT) {
    ESP_LOGW(TAG,
             "Requested volume %u%% exceeds max, clamping to %u%%",
             volume_percent, AUDIO_VOLUME_MAX_PERCENT);
    volume_percent = AUDIO_VOLUME_MAX_PERCENT;
  }

  // Calculate length using the symbols generated from audio.pcm
  const size_t audio_len = audio_data_end - audio_data_start;

  // Scale and write in fixed-size chunks via a static buffer, rather
  // than heap-allocating a copy of the whole clip (which can
  // fail/fragment the heap for larger clips).
  static uint8_t s_chunk_buf[AUDIO_SCALE_CHUNK_BYTES];
  size_t offset = 0;
  while (offset < audio_len) {
    size_t chunk_len = audio_len - offset;
    if (chunk_len > AUDIO_SCALE_CHUNK_BYTES) {
      chunk_len = AUDIO_SCALE_CHUNK_BYTES;
    }

    scale_samples_for_volume(audio_data_start + offset, s_chunk_buf,
                             chunk_len, volume_percent);

    scale_for_max_voltage_safety(s_chunk_buf, chunk_len);

    // dac_continuous_write() can hang forever waiting on an internal
    // DMA descriptor that is never freed - this is a known,
    // unresolved bug in ESP-IDF's dac_continuous driver (see
    // https://github.com/espressif/arduino-esp32/discussions/11090),
    // not something caused by the data we're writing. Rather than
    // block indefinitely, give it a bounded timeout and, if it times
    // out, reset the driver (disable+enable) and retry the same chunk
    // a few times before giving up on this clip.
    size_t bytes_written = 0;
    const int kWriteTimeoutMs = 200;
    const int kMaxRetries = 5;
    int attempt = 0;
    esp_err_t err;
    while (1) {
      err = dac_continuous_write(s_dac_handle, s_chunk_buf, chunk_len,
                                 &bytes_written, kWriteTimeoutMs);
      if (err == ESP_OK) {
        break;
      }

      attempt++;
      ESP_LOGW(TAG,
               "dac_continuous_write failed/timed out (err=%d), "
               "attempt %d/%d; "
               "resetting DAC driver",
               err, attempt, kMaxRetries);
      dac_continuous_disable(s_dac_handle);
      dac_continuous_enable(s_dac_handle);

      if (attempt >= kMaxRetries) {
        ESP_LOGE(TAG, "giving up on this chunk after %d retries",
                 attempt);
        break;
      }
    }
    offset += chunk_len;
  }

  // Wait until physical playback completes based on the audio
  // duration
  TickType_t playback_duration_ticks =
      pdMS_TO_TICKS((audio_len * 1000) / AUDIO_SAMPLE_RATE_HZ);
  vTaskDelay(playback_duration_ticks > 0 ? playback_duration_ticks
                                         : 1);
}
