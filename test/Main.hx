import extension.linuxtools.*;

class Main
{
	static function main()
	{
		Sys.println('supported ${LinuxTools.supported}');
		Sys.println(SystemInfo.summary());
		Sys.println('host ${SystemInfo.hostname()} user ${SystemInfo.username()} uptime ${Math.round(SystemInfo.uptimeSeconds())}s peak ${SystemInfo.processPeakMemoryMB()} MB load ${SystemInfo.loadAverage()}');
		Sys.println('wayland ${Desktop.isWayland()} deck ${Desktop.isSteamDeck()} gamescope ${Desktop.isGamescope()} dark ${Desktop.darkMode()}');
		Sys.println('battery ${Power.batteryLevel()} ${Power.batteryState()} ac ${Power.onAC()} temp ${Power.cpuTemperature()} save ${Power.shouldSave()}');
		Sys.println('config ${XdgPaths.config("multislice")} cache ${XdgPaths.cache()} docs ${XdgPaths.userDir(DOCUMENTS)} exe ${XdgPaths.executableFolder()}');
		Sys.println('sh ${Launcher.commandExists("sh")} notify ${Launcher.canNotify()} run ${Launcher.run("true")}');
		Sys.println('gamemode ${GameMode.available()} ${GameMode.status()} start ${GameMode.start()}');
		Sys.println('lock ${SingleInstance.lock("lt-haxe-test")} locked ${SingleInstance.locked}');
		SingleInstance.unlock();
		Sys.println('priority ${Performance.priority()} set ${Performance.setPriority(5)} now ${Performance.priority()}');
		Sys.println('crash ${CrashHandler.install("/tmp/lt-haxe-crash.log")} last ${CrashHandler.lastCrash()}');
		Sys.println('gpus ${Gpu.list().length} primary ${Gpu.primary()?.vendor} hybrid ${Gpu.isHybrid()} vram ${Gpu.vramMegabytes()} MB temp ${Gpu.temperature()}');
		Sys.println('inputs ${InputDevices.list().length} gamepads ${InputDevices.gamepads().length} touch ${InputDevices.hasTouchscreen()} steam ${InputDevices.steamInputActive()}');
		Sys.println('online ${Network.online()} kind ${Network.connectionKind()} interfaces ${Network.interfaces().length}');
		Sys.println('audio ${Audio.server()} cards ${Audio.soundCards()} buffer ${Audio.suggestedBufferMs()} ms');
		Sys.println('locale ${Locale.code()} language ${Locale.language()} preferred ${Locale.preferredLanguages()} tz ${Locale.timezone()} 24h ${Locale.uses24HourClock()}');
	}
}
