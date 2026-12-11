package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

class Performance
{
	public static var sleepBlocked(default, null):Bool = false;

	public static function priority():Int
	{
		#if (cpp && linux && !android)
		return NativeLinux.getPriority();
		#else
		return 0;
		#end
	}

	public static function setPriority(value:Int):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.setPriority(value) == 1;
		#else
		return false;
		#end
	}

	public static function blockSleep(?reason:String):Bool
	{
		#if (cpp && linux && !android)
		sleepBlocked = NativeLinux.inhibitSleep(cpp.ConstCharStar.fromString(reason ?? "Playing" ?? "")) == 1;
		return sleepBlocked;
		#else
		return false;
		#end
	}

	public static function allowSleep():Void
	{
		#if (cpp && linux && !android)
		NativeLinux.releaseSleep();
		#end
		sleepBlocked = false;
	}
}
