# Keyboard Repeater

Arduino Uno R3 firmware that enumerates as a USB keyboard and periodically types configurable text followed by Enter and Ctrl+Tab. No host application or external hardware is required on a genuine Uno R3 with an ATmega16U2 USB interface.

## Configuration

Edit [firmware/config.h](firmware/config.h) before building:

- REPEAT_TEXT: printable ASCII, 1–80 characters; see config.h for current value.
- INTERVAL_MINUTES: base pause in whole minutes (1–1440); see config.h for current value.
- JITTER_SECONDS: random adjustment in either direction, in seconds; default 5. Must be smaller than the base interval in seconds.

The first entry starts 60 seconds after USB configuration, regardless of the configured interval or jitter. Subsequent pauses use INTERVAL_MINUTES and JITTER_SECONDS and begin after Ctrl+Tab is released. Each keystroke (including Enter and Ctrl+Tab) is separated by a randomly selected 100–200 ms, with a 15 ms key hold and explicit release. USB scheduling can lengthen actual delays. Only a processor restart (such as removing power) starts a new 60-second startup delay. USB suspend, reset or reconfiguration while the processor remains powered preserves a pending wait; a partially typed entry is abandoned and a full repeat pause is scheduled. Timing counts USB frame milliseconds, so time spent suspended may extend the wall-clock pause. Randomness is pseudorandom, seeded from USB setup timing; not cryptographic.

## Build (Ubuntu/Linux)

    sudo apt-get install git make gcc gcc-avr avr-libc binutils-avr dfu-programmer
    make test
    make firmware

The build fetches LUFA release LUFA-170418 and produces build/keyboard-repeater.hex. GitHub Actions also compiles and uploads that HEX as an artifact; the artifact uses the checked-in configuration.

## Download a prebuilt firmware

For a successful main-branch build, download the raw `keyboard-repeater.hex` from [GitHub Releases](https://github.com/mbush91/arduino-keyboard-emulator/releases). Each successful main build publishes a separate release tied to its commit, along with a SHA-256 checksum; these assets do not expire like Actions artifacts. The firmware uses the configuration checked into that commit.

Optionally download `keyboard-repeater.hex.sha256` into the same directory and run:

    sha256sum -c keyboard-repeater.hex.sha256

Use the downloaded HEX in the flashing instructions below instead of `build/keyboard-repeater.hex`. Pull request builds only publish temporary Actions artifacts and cannot publish releases.

## Flash the Uno R3

This project runs directly on the ATmega16U2 USB controller, not the ATmega328P sketch processor. Arduino IDE Keyboard.h is not supported on the stock Uno R3. Check the marking on the USB controller near the USB-B socket; CH340-based clones are not supported. Back up any custom USB firmware first. The main ATmega328P sketch is not changed, but normal USB serial and sketch uploads will be unavailable until the original USB firmware is restored.

1. Connect the Uno to your own computer with USB. Open a blank text editor for testing.
2. Enter DFU mode using the two RESET/GND pins of the **USB interface** ICSP header, as shown in [Arduino's DFU guide](https://support.arduino.cc/hc/en-us/articles/4410804625682-Set-the-Atmega16U2-8U2-chip-on-UNO-Rev3-or-earlier-and-Mega-boards-to-DFU-mode).
3. Verify the DFU device with lsusb, then run:

       sudo dfu-programmer atmega16u2 erase
       sudo dfu-programmer atmega16u2 flash build/keyboard-repeater.hex
       sudo dfu-programmer atmega16u2 reset

4. Unplug and reconnect. Use a test editor with harmless tabs; Ctrl+Tab may switch tabs or change focus depending on the application. The board sends input to the active application. Unplug to stop it.

Use on computers you own or have permission to operate. Do not configure passwords, shell commands, or other sensitive/destructive text. Select a US keyboard layout and turn Caps Lock off; other layouts and lock states can change the characters. Avoid running other sketches that actively manipulate the USB interface. This firmware is for personal development and retains LUFA's development-only USB VID/PID; obtain an assigned identifier before distributing a product.

## Restore normal Arduino USB serial

Return the USB controller to DFU mode and follow [Arduino's official restore guide](https://support.arduino.cc/hc/en-us/articles/4408887452434-Flash-the-USB-to-serial-firmware-for-UNO-Rev3-and-earlier-and-Mega-boards). Use the official Arduino-usbserial-atmega16u2-Uno-Rev3.hex for the UNO R3, not the combined DFU/ISP image. Erase, flash that file, reset and reconnect. This restores normal sketch uploads without touching the ATmega328P.

## Tests

Host unit tests cover printable ASCII mapping, press/release sequencing, fixed startup and repeat timing, USB interruption recovery, jitter, invalid configuration, and clock rollover. CI also builds the AVR firmware and checks the application flash budget. Hardware enumeration, actual key timing and DFU recovery must still be verified on a physical board.

USB implementation uses the [LUFA keyboard demo descriptors and build system](https://github.com/abcminiuser/lufa/tree/LUFA-170418) (Dean Camera, 2017; license retained in the dependency).
