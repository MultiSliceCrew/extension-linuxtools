package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract UserDir(String) to String
{
	var DESKTOP = "DESKTOP";
	var DOCUMENTS = "DOCUMENTS";
	var DOWNLOAD = "DOWNLOAD";
	var MUSIC = "MUSIC";
	var PICTURES = "PICTURES";
	var VIDEOS = "VIDEOS";
	var TEMPLATES = "TEMPLATES";
	var PUBLICSHARE = "PUBLICSHARE";
}

class XdgPaths
{
	public static function config(?app:String):String
	{
		return join(xdg(0), app);
	}

	public static function data(?app:String):String
	{
		return join(xdg(1), app);
	}

	public static function cache(?app:String):String
	{
		return join(xdg(2), app);
	}

	public static function state(?app:String):String
	{
		return join(xdg(3), app);
	}

	public static function runtime():String
	{
		return xdg(4);
	}

	public static function home():String
	{
		return xdg(5);
	}

	public static function userDir(dir:UserDir):String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.userDir(LinuxTools.native(dir)));
		#else
		return "";
		#end
	}

	public static function executable():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.executablePath());
		#else
		return "";
		#end
	}

	public static function executableFolder():String
	{
		var path:String = executable();
		var slash:Int = path.lastIndexOf("/");
		return slash > 0 ? path.substr(0, slash) : path;
	}

	static function xdg(kind:Int):String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.xdgDir(kind));
		#else
		return "";
		#end
	}

	static function join(base:String, app:Null<String>):String
	{
		if (app == null || app.length == 0 || base.length == 0) return base;
		return base + "/" + app;
	}
}
