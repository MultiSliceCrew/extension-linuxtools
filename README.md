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
```

## Classes

| Class | What it does |
| --- | --- |
| `SystemInfo` | Distro name, id and version, kernel, architecture, host and user name, CPU model and cores, total and free memory, memory used by the game (current and peak), uptime, load average and `summary()`. |
| `Desktop` | Display server (`WAYLAND`, `X11`, `TTY`), desktop name, Steam Deck and gamescope detection, sandbox (`FLATPAK`, `SNAP`, `APPIMAGE`, `STEAM`) and dark mode. |
| `Power` | Battery level and state, whether the game runs on AC power, CPU temperature and `shouldSave()` for low battery. |
| `XdgPaths` | XDG config, data, cache, state and runtime folders (with an app subfolder), home, user folders like `DOCUMENTS` or `DOWNLOAD`, and the game executable path. |
| `Launcher` | Opens files, folders and links with the desktop's default app, shows desktop notifications, checks commands and runs shell commands in the background. |
| `GameMode` | Asks Feral GameMode to boost the system while the game runs, when `libgamemode` is installed. |
| `SingleInstance` | Keeps one copy of the game running with a lock file in the runtime folder. |
| `Performance` | Reads and changes the process priority, and blocks idle and sleep while the game needs the screen on. |
| `CrashHandler` | Writes the signal and a native backtrace to a file when the game crashes, and gives back the last crash on the next start. |

`LinuxTools.supported` tells whether the native part is available on the current build.

## License

MIT
