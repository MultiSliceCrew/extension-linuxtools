package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract Urgency(Int) to Int
{
	var LOW = 0;
	var NORMAL = 1;
	var CRITICAL = 2;
}

class Launcher
{
	public static function open(target:String):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.open(LinuxTools.native(target)) == 1;
		#else
		return false;
		#end
	}

	public static function notify(title:String, ?body:String, ?icon:String, urgency:Urgency = NORMAL, timeoutMilliseconds:Int = -1):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.notify(LinuxTools.native(title), LinuxTools.native(body), LinuxTools.native(icon), urgency, timeoutMilliseconds) == 1;
		#else
		return false;
		#end
	}

	public static function canNotify():Bool
	{
		return commandExists("notify-send");
	}

	public static function commandExists(name:String):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.commandExists(LinuxTools.native(name)) == 1;
		#else
		return false;
		#end
	}

	public static function run(command:String):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.run(LinuxTools.native(command)) == 1;
		#else
		return false;
		#end
	}
}
