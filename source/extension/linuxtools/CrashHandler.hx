package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

class CrashHandler
{
	public static var installed(default, null):Bool = false;

	public static function install(path:String):Bool
	{
		#if (cpp && linux && !android)
		installed = NativeLinux.crashHandler(LinuxTools.native(path)) == 1;
		return installed;
		#else
		return false;
		#end
	}

	public static function lastCrash():Null<String>
	{
		#if (cpp && linux && !android)
		var text:String = LinuxTools.text(NativeLinux.lastCrash());
		return text.length == 0 ? null : text;
		#else
		return null;
		#end
	}
}
