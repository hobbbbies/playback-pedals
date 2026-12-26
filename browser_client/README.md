# Chrome extension setup

1. Connect the ESP32 and identify its serial device with `ls /dev/cu.*`.
2. With the ESP-IDF environment enabled, flash the pedal firmware from the `esp` directory:

   ```sh
   idf.py -p /dev/cu.YOUR_DEVICE flash
   ```

   Close `idf.py monitor` before starting the native host; both need exclusive access to the serial device.
3. In Chrome, open `chrome://extensions`, enable Developer mode, select **Load unpacked**, and choose the `browser_client/chrome` directory.
4. Copy the extension ID shown on its card, then install and register the macOS native host:

   ```sh
   ./browser_client/USB_listener/install_chrome_native_host.sh <extension-id> <serial-device>
   ```

   For example, replace `<serial-device>` with the selected `/dev/cu.*` path. Re-run the installer if the serial device or extension ID changes.
5. Reload the extension and open a YouTube video. The service worker connects to the native host, which reads pedal lines from the serial device and forwards loop-toggle messages to the active tab.

The native host prints protocol frames only to stdout; diagnostic output goes to stderr. The installer currently targets Google Chrome on macOS and requires `clang++` and `python3`.
