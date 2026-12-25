package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract PressureResource(Int) to Int
{
	var CPU = 0;
	var MEMORY = 1;
	var IO = 2;
}

/**
 * How much time programs spend waiting because something is missing (pressure stall information), which
 * shows problems before they become long freezes. -1 on systems that do not measure it.
 */
class Pressure
{
	/**
	 * Memory pressure from which `memoryIsLow` says yes, as a percentage of the last 10 seconds.
	 */
	public static var lowMemoryPressure:Float = 10;

	/**
	 * Free memory in MB under which `memoryIsLow` says yes, even without pressure.
	 */
	public static var lowMemoryMB:Float = 150;

	/**
	 * Whether this system measures the pressure.
	 */
	public static function available():Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.pressure(1, 0, 10) >= 0;
		#else
		return false;
		#end
	}

	/**
	 * Percentage of the time in which at least one program was waiting for the resource.
	 * 
	 * @param seconds The average of the last 10, 60 or 300 seconds
	 */
	public static function some(resource:PressureResource, seconds:Int = 10):Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.pressure(resource, 0, seconds);
		#else
		return -1;
		#end
	}

	/**
	 * Percentage of the time in which every program was waiting for the resource, so nothing advanced.
	 */
	public static function full(resource:PressureResource, seconds:Int = 10):Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.pressure(resource, 1, seconds);
		#else
		return -1;
		#end
	}

	/**
	 * Whether the computer is running out of memory, a good moment to free what the game does not need.
	 */
	public static function memoryIsLow():Bool
	{
		if (some(MEMORY) >= lowMemoryPressure) return true;
		final free:Float = SystemInfo.memoryAvailableMB();
		return free >= 0 && free < lowMemoryMB;
	}

	/**
	 * Whether the disk is making programs wait, for example while something is copied.
	 */
	public static function diskIsBusy(percentage:Float = 25):Bool
	{
		return some(IO) >= percentage;
	}
}
