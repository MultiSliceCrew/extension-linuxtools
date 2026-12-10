package extension.linuxtools;

#if (cpp && linux && !android)
import extension.linuxtools.native.NativeLinux;
#end

enum abstract DisplayServer(String) to String
{
	var WAYLAND = "wayland";
	var X11 = "x11";
	var TTY = "tty";
	var UNKNOWN = "unknown";
}

enum abstract Sandbox(String) to String
{
	var NONE = "none";
	var FLATPAK = "flatpak";
	var SNAP = "snap";
	var APPIMAGE = "appimage";
	var STEAM = "steam";
}

class Desktop
{
	public static function displayServer():DisplayServer
	{
		#if (cpp && linux && !android)
		return switch (LinuxTools.text(NativeLinux.sessionType()).toLowerCase())
		{
			case "wayland": WAYLAND;
			case "x11": X11;
			case "tty": TTY;
			default: UNKNOWN;
		}
		#else
		return UNKNOWN;
		#end
	}

	public static function isWayland():Bool
	{
		return displayServer() == WAYLAND;
	}

	public static function desktopName():String
	{
		#if (cpp && linux && !android)
		return LinuxTools.text(NativeLinux.desktop());
		#else
		return "";
		#end
	}

	public static function isSteamDeck():Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.isSteamDeck() == 1;
		#else
		return false;
		#end
	}

	public static function isGamescope():Bool
	{
		#if (cpp && linux && !android)
		return NativeLinux.isGamescope() == 1;
		#else
		return false;
		#end
	}

	public static function sandbox():Sandbox
	{
		#if (cpp && linux && !android)
		return switch (LinuxTools.text(NativeLinux.sandbox()))
		{
			case "flatpak": FLATPAK;
			case "snap": SNAP;
			case "appimage": APPIMAGE;
			case "steam": STEAM;
			default: NONE;
		}
		#else
		return NONE;
		#end
	}

	public static function darkMode():Null<Bool>
	{
		#if (cpp && linux && !android)
		var value:Int = NativeLinux.darkMode();
		return value < 0 ? null : value == 1;
		#else
		return null;
		#end
	}
}
