package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract BatteryState(Int) to Int
{
	var NONE = -1;
	var UNKNOWN = 0;
	var CHARGING = 1;
	var DISCHARGING = 2;
	var FULL = 3;
	var NOT_CHARGING = 4;
}

class Power
{
	public static function hasBattery():Bool
	{
		return batteryLevel() >= 0;
	}

	public static function batteryLevel():Int
	{
		#if (cpp && linux && !android)
		return NativeLinux.batteryLevel();
		#else
		return -1;
		#end
	}

	public static function batteryState():BatteryState
	{
		#if (cpp && linux && !android)
		return cast NativeLinux.batteryState();
		#else
		return NONE;
		#end
	}

	public static function onAC():Null<Bool>
	{
		#if (cpp && linux && !android)
		var value:Int = NativeLinux.onAc();
		return value < 0 ? null : value == 1;
		#else
		return null;
		#end
	}

	public static function cpuTemperature():Float
	{
		#if (cpp && linux && !android)
		return NativeLinux.cpuTemperature();
		#else
		return -1;
		#end
	}

	public static function shouldSave(lowBattery:Int = 20):Bool
	{
		var level:Int = batteryLevel();
		return level >= 0 && level <= lowBattery && batteryState() != CHARGING && onAC() != true;
	}
}
