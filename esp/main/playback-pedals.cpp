#include "driver/gpio.h"
#include "esp_err.h"
#include <string>
using namespace std;

constexpr gpio_num_t PAUSE_PEDAL = GPIO_NUM_25;
constexpr gpio_num_t FF_PEDAL = GPIO_NUM_26;
constexpr gpio_num_t RWND_PEDAL = GPIO_NUM_27;
constexpr gpio_num_t LOOP_PEDAL = GPIO_NUM_33;

bool read_pause_pedal()
{
    return gpio_get_level(PAUSE_PEDAL) == 0;
}

bool read_ff_pedal()
{
    return gpio_get_level(FF_PEDAL) == 0;
}

bool read_rwnd_pedal()
{
    return gpio_get_level(RWND_PEDAL) == 0;
}

bool read_loop_pedal()
{
    return gpio_get_level(LOOP_PEDAL) == 0;
}

enum UART_COMMANDS {
    HANDLE_PLAYBACK,
    FF,
    REWIND,
    LOOP,
};

/* 
 * UART interfacing functions 
 * Sends UART_COMMANDS enum to connected laptop
 * Should we be sending an enum? To interface it is just integer values
 * String typed enum would be better
*/

void send_enum(UART_COMMANDS cmd) {
    string enum_str = "";
    switch(cmd) {
        case HANDLE_PLAYBACK:
            enum_str = "HANDLE_PLAYBACK";
            break;
        case FF:
            enum_str = "FF";
            break;
        case REWIND:
            enum_str = "REWIND";
            break;
        case LOOP:
            enum_str = "LOOP";
            break;
    }
    puts(("PEDAL CMD: " + to_string(cmd) + "(" + enum_str + ")").c_str());
}

/* 
 * How much should the ESP be concerned with holding state? 
 * I think it should be a dumb controller 
 * Since Its not possible to confirm or deny success 
*/

void handle_playback() {
  send_enum(HANDLE_PLAYBACK);  
}

void fast_forward() {
    send_enum(FF);
};

void rewind() {
    send_enum(REWIND);
}

void handle_loop() {
    send_enum(LOOP);
}

/* 
 * Polls all four pedals
 */
void poll_pedals() {
    bool pause_pedal = read_pause_pedal();
    bool ff_pedal = read_pause_pedal();
    bool rwnd_pedal = read_pause_pedal();
    bool loop_pedal = read_pause_pedal();

    if (pause_pedal) {
        handle_playback();
    } 
    if (ff_pedal) {
        fast_forward();
    }

    if (rwnd_pedal) {
        rewind();
    }

    if (loop_pedal) {
        handle_loop();
    }
}

extern "C" void app_main(void)
{
    const gpio_config_t pedal_config = {
        .pin_bit_mask = (1ULL << PAUSE_PEDAL) | (1ULL << FF_PEDAL) |
                        (1ULL << RWND_PEDAL) | (1ULL << LOOP_PEDAL),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&pedal_config));
}
