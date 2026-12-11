package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract InstanceResult(Int) to Int
{
	var FAILED = -1;
	var ALREADY_RUNNING = 0;
	var ACQUIRED = 1;
}

class SingleInstance
{
	public static var locked(default, null):Bool = false;

	public static function lock(name:String):InstanceResult
	{
		#if (cpp && linux && !android)
		var result:Int = NativeLinux.instanceLock(cpp.ConstCharStar.fromString(name ?? ""));
		locked = result == 1;
		return cast result;
		#else
		return FAILED;
		#end
	}

	public static function unlock():Void
	{
		#if (cpp && linux && !android)
		NativeLinux.instanceUnlock();
		#end
		locked = false;
	}
}
