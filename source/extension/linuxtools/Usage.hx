package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

/**
 * How much of the computer is being used, by everything and by the game alone.
 *
 * The percentages compare two moments: the first call returns -1 and each of the next ones covers the time since
 * the one before, so ask once or twice per second. What the system does not tell is -1.
 */
class Usage
{
	/**
	 * Use of all the processors together, from 0 to 100.
	 */
	public static function cpu():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.cpuUsage();
		#else
		return -1;
		#end
	}

	/**
	 * Use of the processor by the game, where 100 is one whole core.
	 */
	public static function processCpu():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.processCpuUsage();
		#else
		return -1;
		#end
	}

	/**
	 * Current speed of the processors in MHz, the average of all of them.
	 */
	public static function cpuFrequency():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.cpuFrequency(0);
		#else
		return -1;
		#end
	}

	/**
	 * Highest speed the processor can reach, in MHz.
	 */
	public static function cpuMaxFrequency():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.cpuFrequency(1);
		#else
		return -1;
		#end
	}

	/**
	 * How the system picks the speed of the processor, such as `powersave`, `schedutil` or `performance`.
	 */
	public static function cpuGovernor():String
	{
		#if (cpp && linux && !android)
		return NativeLinux.cpuGovernor().toString();
		#else
		return "";
		#end
	}

	/**
	 * Whether the processor slowed down because of the heat since the last call. Intel only.
	 */
	public static function cpuThrottled():Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.cpuThrottled() == 1;
		#else
		return false;
		#end
	}

	/**
	 * Threads of the game.
	 */
	public static function threads():Int
	{
		#if (cpp && linux && !android)
		return NativeLinux.threadCount();
		#else
		return -1;
		#end
	}

	/**
	 * Files, sockets and devices the game has open.
	 */
	public static function openFiles():Int
	{
		#if (cpp && linux && !android)
		return NativeLinux.openFiles();
		#else
		return -1;
		#end
	}

	/**
	 * How many files the game may have open at the same time.
	 */
	public static function openFilesLimit():Int
	{
		#if (cpp && linux && !android)
		return NativeLinux.openFilesLimit();
		#else
		return -1;
		#end
	}

	/**
	 * Asks for a higher limit of open files. Many systems start at 1024, which games with lots of mods can reach.
	 * 
	 * @return The limit after asking
	 */
	public static function raiseOpenFilesLimit(wanted:Int = 8192):Int
	{
		#if (cpp && linux && !android)
		return NativeLinux.raiseOpenFiles(wanted);
		#else
		return -1;
		#end
	}

	/**
	 * Use of the graphics card by everything, from 0 to 100. AMD cards, and NVIDIA ones with the official driver.
	 */
	public static function gpu():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.gpuUsage();
		#else
		return -1;
		#end
	}

	/**
	 * Use of the graphics card by the game, from 0 to 100. Mesa drivers, such as the ones of Intel and AMD, on Linux 5.19 or newer.
	 */
	public static function processGpu():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.processGpuUsage();
		#else
		return -1;
		#end
	}

	/**
	 * Memory of the graphics card in use, in MB.
	 */
	public static function gpuMemoryMB():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.gpuMemory(0);
		#else
		return -1;
		#end
	}

	/**
	 * Memory of the graphics card, in MB.
	 */
	public static function gpuMemoryTotalMB():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.gpuMemory(1);
		#else
		return -1;
		#end
	}

	/**
	 * Memory the system moved to the disk or compressed, in MB.
	 */
	public static function swapMB():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.swapUsed();
		#else
		return -1;
		#end
	}
}
