# Changelog

## 1.1.0

- Added `Gpu` with the graphics cards (vendor, PCI id, driver, VRAM and primary card), hybrid and virtual machine detection, PRIME offload, the NVIDIA proprietary driver and the GPU temperature.
- Added `InputDevices` for gamepads, keyboards, mice and touchscreens, with virtual and Bluetooth flags and Steam Input detection.
- Added `Network` to know whether the computer is online and which kind of connection it uses.
- Added `Audio` to find the audio server, the sound cards and a suggested buffer size.
- Added `Locale` for the system locale, preferred languages, timezone and clock format.

## 1.0.0

- First release with `SystemInfo`, `Desktop`, `Power`, `XdgPaths`, `Launcher`, `GameMode`, `SingleInstance`, `Performance` and `CrashHandler`, backed by one C file.
