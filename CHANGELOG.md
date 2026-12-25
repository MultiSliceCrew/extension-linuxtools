# Changelog

## 1.2.0

- Added `Usage` with the processor use of the computer and the game, processor speed, governor and throttling, graphics card use and memory on AMD and NVIDIA, the part of the graphics card the game uses on Mesa drivers, swap, threads and open files, and `raiseOpenFilesLimit` for systems that start at 1024.
- Added `Pressure`, which reads the pressure stall information of the kernel to know when the memory, the processor or the disk make programs wait.
- Added `Sensors` with every temperature, fan and power sensor.
- Added `DesktopEntry` to put games that come in a zip file or an AppImage in the applications menu, with icon, links and file types.
- `Power.devices` and `Power.gamepads` give the batteries of wireless controllers, keyboards, mice and headsets.
- `Launcher.reveal` shows a file selected in the file manager.
- `Desktop.overlays` finds MangoHud, vkBasalt, Steam, OBS and gamescope, and `Desktop.forcedVsync` tells what the user forced in the driver.
- `Gpu.temperature` works with the NVIDIA driver.

## 1.1.0

- Added `Gpu` with the graphics cards (vendor, PCI id, driver, VRAM and primary card), hybrid and virtual machine detection, PRIME offload, the NVIDIA proprietary driver and the GPU temperature.
- Added `InputDevices` for gamepads, keyboards, mice and touchscreens, with virtual and Bluetooth flags and Steam Input detection.
- Added `Network` to know whether the computer is online and which kind of connection it uses.
- Added `Audio` to find the audio server, the sound cards and a suggested buffer size.
- Added `Locale` for the system locale, preferred languages, timezone and clock format.

## 1.0.0

- First release with `SystemInfo`, `Desktop`, `Power`, `XdgPaths`, `Launcher`, `GameMode`, `SingleInstance`, `Performance` and `CrashHandler`, backed by one C file.
