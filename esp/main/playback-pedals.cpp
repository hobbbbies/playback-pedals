#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <cstdio>

namespace {

constexpr gpio_num_t PAUSE_PEDAL = GPIO_NUM_25;
constexpr gpio_num_t FF_PEDAL = GPIO_NUM_26;
constexpr gpio_num_t RWND_PEDAL = GPIO_NUM_27;
constexpr gpio_num_t LOOP_PEDAL = GPIO_NUM_33;

constexpr TickType_t POLL_INTERVAL = pdMS_TO_TICKS(10);
constexpr unsigned DEBOUNCE_SAMPLES = 3;

struct PedalInput {
    gpio_num_t pin;
    const char* command;
    bool last_sample;
    bool stable_state;
    unsigned consecutive_samples;
};

PedalInput pedals[] = {
    {PAUSE_PEDAL, "0(HANDLE_PLAYBACK)", false, false, 0},
    {FF_PEDAL, "1(FF)", false, false, 0},
    {RWND_PEDAL, "2(REWIND)", false, false, 0},
    {LOOP_PEDAL, "3(LOOP)", false, false, 0},
};

void pollPedals()
{
    for (auto& pedal : pedals) {
        const bool pressed = gpio_get_level(pedal.pin) == 0;

        if (pressed != pedal.last_sample) {
            pedal.last_sample = pressed;
            pedal.consecutive_samples = 1;
            continue;
        }

        if (pedal.consecutive_samples < DEBOUNCE_SAMPLES) {
            ++pedal.consecutive_samples;
        }

        if (pedal.consecutive_samples == DEBOUNCE_SAMPLES
            && pedal.stable_state != pedal.last_sample) {
            pedal.stable_state = pedal.last_sample;
            if (pedal.stable_state) {
                std::printf("PEDAL CMD: %s\n", pedal.command);
            } else {
                std::printf("DEBUG: PEDAL NOT IN STABLE STATE\n");
            }
        }
    }
}

} // namespace

extern "C" void app_main(void)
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

    for (auto& pedal : pedals) {
        const bool pressed = gpio_get_level(pedal.pin) == 0;
        pedal.last_sample = pressed;
        pedal.stable_state = pressed;
        pedal.consecutive_samples = DEBOUNCE_SAMPLES;
    }

    while (true) {
        pollPedals();
        vTaskDelay(POLL_INTERVAL);
    }
    std::printf("should not get here");
}
