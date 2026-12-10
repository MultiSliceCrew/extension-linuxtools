package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

class SystemInfo
{
	public static function osName():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.osName());
		#else
		return "";
		#end
	}

	public static function osId():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.osId());
		#else
		return "";
		#end
	}

	public static function osVersion():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.osVersion());
		#else
		return "";
		#end
	}

	public static function kernel():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.kernel());
		#else
		return "";
		#end
	}

	public static function arch():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.arch());
		#else
		return "";
		#end
	}

	public static function hostname():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.hostname());
		#else
		return "";
		#end
	}

	public static function username():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.username());
		#else
		return "";
		#end
	}

	public static function cpuModel():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.cpuModel());
		#else
		return "";
		#end
	}

	public static function cpuCores():Int
	{
		#if (cpp && linux && !android)
		return NativeLinux.cpuCores();
		#else
		return 1;
		#end
	}

	public static function memoryTotalMB():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.memoryTotal();
		#else
		return -1;
		#end
	}

	public static function memoryAvailableMB():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.memoryAvailable();
		#else
		return -1;
		#end
	}

	public static function processMemoryMB():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.processMemory();
		#else
		return -1;
		#end
	}

	public static function processPeakMemoryMB():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.processPeakMemory();
		#else
		return -1;
		#end
	}

	public static function uptimeSeconds():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.uptime();
		#else
		return -1;
		#end
	}

	public static function loadAverage():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.loadAverage();
		#else
		return -1;
		#end
	}

	public static function summary():String
	{
		var lines:Array<String> = [
			'${osName()} (${arch()}), kernel ${kernel()}',
			'CPU: ${cpuModel()} x${cpuCores()}',
			'Memory: ${Math.round(memoryAvailableMB())} / ${Math.round(memoryTotalMB())} MB free, game uses ${Math.round(processMemoryMB())} MB',
			'Desktop: ${Desktop.desktopName()} on ${Desktop.displayServer()}, sandbox ${Desktop.sandbox()}'
		];
		if (Desktop.isSteamDeck()) lines.push("Steam Deck");
		return lines.join("\n");
	}
}
