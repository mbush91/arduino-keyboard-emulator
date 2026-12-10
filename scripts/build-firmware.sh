#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
if [[ ! -d build/lufa/.git ]]; then
    git clone --depth 1 --branch LUFA-170418 --recurse-submodules https://github.com/abcminiuser/lufa.git build/lufa
fi
demo=build/lufa/Demos/Device/ClassDriver/Keyboard
cp firmware/Keyboard.c firmware/config.h firmware/repeater.h "$demo/"
# Reuse LUFA's licensed descriptors and build configuration; keep its
# development-only VID/PID and identify the device as a keyboard repeater.
sed -i 's/LUFA Keyboard Demo/Keyboard Repeater/; s/USB_CONFIG_ATTR_RESERVED | USB_CONFIG_ATTR_SELFPOWERED/USB_CONFIG_ATTR_RESERVED/' "$demo/Descriptors.c"
make -C "$demo" clean MCU=atmega16u2 BOARD=NONE F_CPU=16000000
make -C "$demo" MCU=atmega16u2 BOARD=NONE F_CPU=16000000
# Preserve the factory DFU bootloader (upper 4 KiB).
read -r text data _ < <(avr-size "$demo/Keyboard.elf" | awk 'NR==2 {print $1,$2,$3}')
if (( text + data > 12288 )); then
    echo "Firmware exceeds the 12 KiB application flash budget" >&2
    exit 1
fi
cp "$demo/Keyboard.hex" build/keyboard-repeater.hex
avr-size "$demo/Keyboard.elf"
