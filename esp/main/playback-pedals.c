#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum {
    PAUSE_PEDAL = GPIO_NUM_25,
    FF_PEDAL = GPIO_NUM_26,
    RWND_PEDAL = GPIO_NUM_27,
    LOOP_PEDAL = GPIO_NUM_33,
    DEBOUNCE_SAMPLES = 3,
};

static const TickType_t poll_interval = pdMS_TO_TICKS(10);

typedef struct {
    gpio_num_t pin;
    const char *command;
    bool last_sample;
    bool stable_state;
    unsigned consecutive_samples;
} pedal_input_t;

static pedal_input_t pedals[] = {
    { .pin = PAUSE_PEDAL, .command = "0(HANDLE_PLAYBACK)" },
    { .pin = FF_PEDAL, .command = "1(FF)" },
    { .pin = RWND_PEDAL, .command = "2(REWIND)" },
    { .pin = LOOP_PEDAL, .command = "3(LOOP)" },
};

static void poll_pedals(void)
{
    for (size_t i = 0; i < sizeof(pedals) / sizeof(pedals[0]); ++i) {
        pedal_input_t *pedal = &pedals[i];
        const bool pressed = gpio_get_level(pedal->pin) == 0;

        if (pressed != pedal->last_sample) {
            pedal->last_sample = pressed;
            pedal->consecutive_samples = 1;
            continue;
        }

        if (pedal->consecutive_samples < DEBOUNCE_SAMPLES) {
            ++pedal->consecutive_samples;
        }

        if (pedal->consecutive_samples == DEBOUNCE_SAMPLES
            && pedal->stable_state != pedal->last_sample) {
            pedal->stable_state = pedal->last_sample;
            if (pedal->stable_state) {
                printf("PEDAL CMD: %s\n", pedal->command);
            } else {
                printf("DEBUG: PEDAL NOT IN STABLE STATE\n");
            }
        }
    }
}

void app_main(void)
{
    const gpio_config_t pedal_config = {
        .pin_bit_mask = (1ULL << PAUSE_PEDAL) | (1ULL << FF_PEDAL)
                        | (1ULL << RWND_PEDAL) | (1ULL << LOOP_PEDAL),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&pedal_config));

    for (size_t i = 0; i < sizeof(pedals) / sizeof(pedals[0]); ++i) {
        pedal_input_t *pedal = &pedals[i];
        const bool pressed = gpio_get_level(pedal->pin) == 0;
        pedal->last_sample = pressed;
        pedal->stable_state = pressed;
        pedal->consecutive_samples = DEBOUNCE_SAMPLES;
    }

    while (true) {
        poll_pedals();
        vTaskDelay(poll_interval);
    }
}
