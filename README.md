# extension-linuxtools

Linux tools for Haxe/Lime games, written in Haxe and C. Everything is read straight from the system (`/proc`, `/sys`, `/etc/os-release`, environment variables) or done with tools every desktop has, so the game does not need extra libraries to build. On other platforms every function returns a safe default.

## Install

```
haxelib git extension-linuxtools https://github.com/MultiSliceCrew/extension-linuxtools
```

Project.xml:

```xml
<haxelib name="extension-linuxtools" if="linux" />
```

project.hxp:

```haxe
if (isLinux()) addHaxelib('extension-linuxtools');
```

## Usage

```haxe
import extension.linuxtools.*;

trace(SystemInfo.summary());

if (Desktop.isSteamDeck()) useDeckControls();
if (Power.shouldSave()) lowerQuality();

GameMode.start();
Performance.blockSleep("Watching a cutscene");

CrashHandler.install(XdgPaths.state("mygame") + "/native-crash.log");
var crash = CrashHandler.lastCrash();

if (SingleInstance.lock("mygame") == ALREADY_RUNNING) Sys.exit(0);

Launcher.notify("Download finished", "The mod is ready to play", null, NORMAL, 4000);
Launcher.open("https://github.com/MultiSliceCrew");

if (Gpu.isVirtual()) lowerQuality();
var pads = InputDevices.gamepads(false).length;
var language = Locale.language();

trace('GPU ${Usage.gpu()}%, game ${Usage.processCpu()}% of a core');
if (Pressure.memoryIsLow()) freeUnusedImages();
for (pad in Power.gamepads()) trace('${pad.name}: ${pad.level}%');

Launcher.reveal("mods/my-mod/readme.txt");
DesktopEntry.install({id: "com.mycrew.mygame", name: "My Game", icon: "icon.png", schemes: ["mygame"]});
```

## Classes

| Class | What it does |
| --- | --- |
| `SystemInfo` | Distro name, id and version, kernel, architecture, host and user name, CPU model and cores, total and free memory, memory used by the game (current and peak), uptime, load average and `summary()`. |
| `Desktop` | Display server (`WAYLAND`, `X11`, `TTY`), desktop name, Steam Deck and gamescope detection, sandbox (`FLATPAK`, `SNAP`, `APPIMAGE`, `STEAM`), dark mode, overlays such as MangoHud and vertical sync forced by the driver. |
| `Power` | Battery level and state, whether the game runs on AC power, CPU temperature, `shouldSave()` for low battery, and the batteries of wireless controllers, mice, keyboards and headsets. |
| `XdgPaths` | XDG config, data, cache, state and runtime folders (with an app subfolder), home, user folders like `DOCUMENTS` or `DOWNLOAD`, and the game executable path. |
| `Launcher` | Opens files, folders and links with the desktop's default app, shows a file selected in the file manager, shows desktop notifications, checks commands and runs shell commands in the background. |
| `GameMode` | Asks Feral GameMode to boost the system while the game runs, when `libgamemode` is installed. |
| `SingleInstance` | Keeps one copy of the game running with a lock file in the runtime folder. |
| `Performance` | Reads and changes the process priority, and blocks idle and sleep while the game needs the screen on. |
| `CrashHandler` | Writes the signal and a native backtrace to a file when the game crashes, and gives back the last crash on the next start. |
| `Gpu` | Graphics cards with vendor, PCI id, driver, VRAM (AMD) and which one is primary, hybrid laptop and virtual machine detection, PRIME offload, NVIDIA proprietary driver and GPU temperature. |
| `InputDevices` | Gamepads, keyboards, mice and touchscreens from the kernel, with virtual and Bluetooth flags and Steam Input detection. |
| `Network` | Whether a real network interface is up, the interfaces with their kind (`ethernet`, `wifi`, `mobile`, `virtual`) and the best connection kind. |
| `Audio` | The audio server (`PIPEWIRE`, `PULSEAUDIO`, `JACK`, `ALSA`), the sound cards and a suggested buffer size. |
| `Usage` | Processor use of the computer and of the game, processor speed and throttling, graphics card use and memory (AMD, NVIDIA) and the game's own share of it (Mesa drivers), swap, threads and the limit of open files. |
| `Pressure` | How long programs wait for processor, memory or disk (PSI), with `memoryIsLow()` and `diskIsBusy()` to react before the computer freezes. |
| `Sensors` | Temperatures, fans and power of every part that has a sensor. |
| `DesktopEntry` | Adds the game to the applications menu with its icon, links (`mygame://`) and file types, and removes it. |
| `Locale` | The system locale code and language, the preferred languages from `LANGUAGE`, the timezone and whether the region uses a 24 hour clock. |

`LinuxTools.supported` tells whether the native part is available on the current build.

## License

MIT
