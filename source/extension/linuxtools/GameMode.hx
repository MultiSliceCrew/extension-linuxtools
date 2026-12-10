package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract GameModeStatus(Int) to Int
{
	var UNAVAILABLE = -1;
	var INACTIVE = 0;
	var ACTIVE = 1;
	var ACTIVE_FOR_GAME = 2;
}

class GameMode
{
	public static var requested(default, null):Bool = false;

	public static function available():Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.gameModeAvailable() == 1;
		#else
		return false;
		#end
	}

	public static function start():Bool
	{
		#if (cpp && linux && !android)
		if (requested) return true;
		requested = NativeLinux.gameModeRequest(1) == 1;
		return requested;
		#else
		return false;
		#end
	}

	public static function stop():Bool
	{
		#if (cpp && linux && !android)
		if (!requested) return true;
		requested = false;
		return NativeLinux.gameModeRequest(0) == 1;
		#else
		return false;
		#end
	}

	public static function status():GameModeStatus
	{
		#if (cpp && linux && !android)
		var value:Int = NativeLinux.gameModeStatus();
		return value < 0 ? UNAVAILABLE : (value > 2 ? ACTIVE : cast value);
		#else
		return UNAVAILABLE;
		#end
	}
}
