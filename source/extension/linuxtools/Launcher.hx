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
		return NativeLinux.open(cpp.ConstCharStar.fromString(target ?? "")) == 1;
		#else
		return false;
		#end
	}

	/**
	 * Opens the file manager with a file or folder selected. Opens its folder on desktops that can not select it.
	 */
	public static function reveal(path:String):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.reveal(cpp.ConstCharStar.fromString(path ?? "")) == 1;
		#else
		return false;
		#end
	}

	public static function notify(title:String, ?body:String, ?icon:String, urgency:Urgency = NORMAL, timeoutMilliseconds:Int = -1):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.notify(cpp.ConstCharStar.fromString(title ?? ""), cpp.ConstCharStar.fromString(body ?? ""), cpp.ConstCharStar.fromString(icon ?? ""), urgency, timeoutMilliseconds) == 1;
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
		return NativeLinux.commandExists(cpp.ConstCharStar.fromString(name ?? "")) == 1;
		#else
		return false;
		#end
	}

	public static function run(command:String):Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.run(cpp.ConstCharStar.fromString(command ?? "")) == 1;
		#else
		return false;
		#end
	}
}
