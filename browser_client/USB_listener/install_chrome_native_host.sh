#!/bin/bash
set -euo pipefail

if [[ "$(uname -s)" != "Darwin" ]]; then
    echo "This installer currently supports macOS only." >&2
    exit 1
fi

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 <extension-id> <serial-device>" >&2
    exit 1
fi

EXTENSION_ID="$1"
SERIAL_DEVICE="$2"
if [[ ! "$EXTENSION_ID" =~ ^[a-p]{32}$ ]]; then
    echo "Extension ID must be the 32-character ID shown at chrome://extensions." >&2
    exit 1
fi
if [[ ! -c "$SERIAL_DEVICE" ]]; then
    echo "Serial device is not a character device: $SERIAL_DEVICE" >&2
    exit 1
fi

SCRIPT_DIR="$(cd -- "$(dirname -- "$0")" && pwd -P)"
REPO_ROOT="$(cd -- "$SCRIPT_DIR/../.." && pwd -P)"
HOST_NAME="dev.vitanov.playback_pedals"
INSTALL_DIR="$HOME/Library/Application Support/Playback Pedals"
HOST_BINARY="$INSTALL_DIR/playback-pedals-native-host"
HOST_LAUNCHER="$INSTALL_DIR/playback-pedals-native-host-launcher"
HOST_MANIFEST_DIR="$HOME/Library/Application Support/Google/Chrome/NativeMessagingHosts"
HOST_MANIFEST="$HOST_MANIFEST_DIR/$HOST_NAME.json"

mkdir -p "$INSTALL_DIR" "$HOST_MANIFEST_DIR"
clang++ -std=c++17 -Wall -Wextra \
    "$REPO_ROOT/browser_client/USB_listener/listener.cpp" \
    -framework Carbon -framework CoreGraphics \
    -o "$HOST_BINARY"
chmod 700 "$HOST_BINARY"

printf '#!/bin/sh\nexec %q %q\n' "$HOST_BINARY" "$SERIAL_DEVICE" > "$HOST_LAUNCHER"
chmod 700 "$HOST_LAUNCHER"

python3 - "$HOST_MANIFEST" "$HOST_LAUNCHER" "$EXTENSION_ID" "$HOST_NAME" <<'PY'
import json
import sys

manifest_path, launcher_path, extension_id, host_name = sys.argv[1:]
manifest = {
    "name": host_name,
    "description": "Playback Pedals USB serial bridge",
    "path": launcher_path,
    "type": "stdio",
    "allowed_origins": [f"chrome-extension://{extension_id}/"],
}
with open(manifest_path, "w", encoding="utf-8") as manifest_file:
    json.dump(manifest, manifest_file, indent=2)
    manifest_file.write("\n")
PY

chmod 600 "$HOST_MANIFEST"
printf 'Installed native host %s\nManifest: %s\n' "$HOST_NAME" "$HOST_MANIFEST"
