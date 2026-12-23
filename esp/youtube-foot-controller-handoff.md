# YouTube foot controller handoff

Build a wired, four-pedal controller for YouTube playback on a laptop. Use the original ESP32 in this project and its USB serial connection. The hardware and serial approach have been discussed. Pedal firmware, laptop software, and hardware testing are still pending.

## Controls

| Pedal | Behavior | Proposed serial message |
| --- | --- | --- |
| Play/Pause | Toggle playback | `PEDAL PLAY_PAUSE` |
| Back | Seek backward 10 seconds within the current video | `PEDAL SEEK -10` |
| Forward | Seek forward 10 seconds within the current video | `PEDAL SEEK +10` |
| Loop | Start or stop looping | `PEDAL LOOP_TOGGLE` |

Confirm whether Loop should repeat the entire video or a section between two timestamps. If it should repeat a section, also confirm how the user sets the start and end points. YouTube’s desktop shortcuts are `K` for play/pause, `J` for back, and `L` for forward when the player has focus. YouTube exposes whole-video looping through the player context menu. A browser extension can handle the fourth pedal and target the YouTube tab directly if control outside the focused player is needed. [YouTube shortcuts](https://support.google.com/youtube/answer/7631406) · [YouTube Loop help](https://support.google.com/youtube/answer/10788593) · [Chrome native messaging](https://developer.chrome.com/docs/extensions/develop/concepts/native-messaging)

## Hardware and wiring

The user wants inexpensive pedals with a bigger target than bare guitar stomp switches and is comfortable soldering. These two options were discussed. The purchase choice is unconfirmed, and current Amazon prices were unavailable.

- **Gebildet B08CX85433** comes as a pair of plastic momentary SPDT pedals with normally open and normally closed contacts. Each is about 9.9 × 6.1 × 3.8 cm with a 12 cm lead. This suits a shared base with the ESP32 nearby, or the leads can be extended. [Amazon Canada](https://www.amazon.ca/Gebildet-Momentary-Controller-Industrial-Anti-Skid/dp/B08CX85433)
- **NORJIN B09WN6MVVH** comes as a pair of metal momentary SPDT pedals, roughly 4 × 2.5 inches, with about 1.8 m leads. The longer leads make independent floor placement easier. [Amazon Canada](https://www.amazon.ca/NORJIN-250VAC-Momentary-Switch-Nonslip/dp/B09WN6MVVH)

Use two packs for four pedals. Wire each pedal’s COM to the ESP32’s ground and its NO contact to a separate GPIO configured with a pull-up. Insulate the unused NC leads. Confirm COM and NO with a continuity meter before wiring. The pedal switches the ESP32 input to ground when pressed. Choose GPIO numbers once the exact board and its available pins are confirmed.

## Firmware and serial connection

- [`sdkconfig`](../sdkconfig) targets the original `esp32` and configures the console on UART0 at 115200 baud. [`main/main.c`](../main/main.c) currently prints `Hello from ESP-IDF!` from `app_main()`.
- Reuse the board’s USB-to-UART bridge and the USB cable used for flashing. Print one newline-terminated message per debounced press through the ESP32’s `stdout`, for example `puts("PEDAL PLAY_PAUSE")`. A held pedal should produce one event.
- Open the laptop’s USB serial port at **115200 baud, 8N1**. Read complete lines and match the four `PEDAL` messages exactly so boot and debug logs are ignored. The laptop reads from the serial device. ESP32 `stdin` is available if laptop-to-ESP32 commands are added later. [Espressif serial setup](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/establish-serial-connection.html) · [ESP-IDF console I/O](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/stdio.html) · [pySerial examples](https://pyserial.readthedocs.io/en/stable/shortintro.html)
- Bluetooth is disabled in the supplied `sdkconfig`. The repo contains separate Bluetooth audio work documented in [Bluetooth speaker playback](bluetooth-a2dp-speaker.md). The pedal path uses GPIO and USB serial.

## Implementation and verification

1. Confirm the exact ESP32 board, laptop OS and browser, whether the player may need to respond in the background, and the desired looping behavior.
2. Select available GPIOs and implement active-low inputs with debounce and one event per press. Wire and test one pedal before connecting all four.
3. Use `idf.py monitor` to check the message for each pedal and verify that holding and releasing a pedal produces no extra command. Exit the monitor before opening the port in the laptop helper. [IDF Monitor](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/tools/idf-monitor.html)
4. Implement the serial reader and chosen browser integration. Verify all four actions on a YouTube video, including toggling the loop off again and preserving pause state when seeking.
