#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/touch_pad.h"
#include "esp_err.h"
#include "esp_log.h"

#define TOUCH_THRESHOLD_PERCENT  78   // ajuste fino: 60-90 según sensibilidad
#define CALIBRATION_SAMPLES      10
#define CALIBRATION_DELAY_MS     100
#define SCAN_DELAY_MS            20

static const char *TAG = "TouchDirections";

/*
  Cambia aquí los pads que vas a usar para cada dirección.
  Ejemplo:
    UP    -> TOUCH_PAD_NUM7 (GPIO27)
    DOWN  -> TOUCH_PAD_NUM9 (GPIO32)
    LEFT  -> TOUCH_PAD_NUM4 (GPIO13)
    RIGHT -> TOUCH_PAD_NUM6 (GPIO14)
*/
const touch_pad_t pads[] = {
    TOUCH_PAD_NUM7, // UP    (GPIO27)
    TOUCH_PAD_NUM9, // DOWN  (GPIO32)
    TOUCH_PAD_NUM4, // LEFT  (GPIO13)
    TOUCH_PAD_NUM6  // RIGHT (GPIO14)
};

const char *pad_names[] = {
    "UP",
    "DOWN",
    "LEFT",
    "RIGHT"
};

#define N_PADS (sizeof(pads)/sizeof(pads[0]))

static uint16_t base_values[N_PADS];
static uint16_t thresholds[N_PADS];
static bool last_touched[N_PADS];

static bool is_touched_idx(int idx) {
    uint16_t value;
    touch_pad_read_filtered(pads[idx], &value);
    return (value < thresholds[idx]);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Inicializando touch pad...");
    ESP_ERROR_CHECK(touch_pad_init());

    // Configurar cada pad (hardware)
    for (int i = 0; i < N_PADS; ++i) {
        ESP_ERROR_CHECK(touch_pad_config(pads[i], 0));
    }
    // Inicia el filtro (recomendado)
    touch_pad_filter_start(10);

    // Calibración por pad
    ESP_LOGI(TAG, "Calibrando %d pads...", N_PADS);
    for (int i = 0; i < N_PADS; ++i) {
        uint32_t sum = 0;
        uint16_t val;
        vTaskDelay(pdMS_TO_TICKS(100)); // espera a que el filtro estabilice
        for (int s = 0; s < CALIBRATION_SAMPLES; ++s) {
            touch_pad_read_filtered(pads[i], &val);
            sum += val;
            vTaskDelay(pdMS_TO_TICKS(CALIBRATION_DELAY_MS));
        }
        base_values[i] = (uint16_t)(sum / CALIBRATION_SAMPLES);
        thresholds[i] = (base_values[i] * TOUCH_THRESHOLD_PERCENT) / 100;
        last_touched[i] = false;
        ESP_LOGI(TAG, "%s: base=%d threshold=%d (pad %d)", pad_names[i], base_values[i], thresholds[i], pads[i]);
    }

    ESP_LOGI(TAG, "Calibración completa. Escaneando...");

    // Bucle principal: detecta flancos descendentes y envía por serial
    while (1) {
        for (int i = 0; i < N_PADS; ++i) {
            bool touched = is_touched_idx(i);
            if (touched && !last_touched[i]) {
                // Flanco de inicio del toque
                printf("%s\n", pad_names[i]); // Salida por USB/Serial
                fflush(stdout);
                ESP_LOGI(TAG, "Touch detectado en %s (pad %d)", pad_names[i], pads[i]);
            }
            last_touched[i] = touched;
        }
        vTaskDelay(pdMS_TO_TICKS(SCAN_DELAY_MS));
    }
}
