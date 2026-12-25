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
		return switch (NativeLinux.sessionType().toString().toLowerCase())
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
		return NativeLinux.desktop().toString();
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
		return switch (NativeLinux.sandbox().toString())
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

	/**
	 * Tools that draw over the game or change its picture, such as `MangoHud`, `vkBasalt` or `Steam`. Useful in
	 * problem reports, because they are behind many strange crashes.
	 */
	public static function overlays():Array<String>
	{
		final result:Array<String> = [];
		#if (sys && linux && !android)
		final preload:String = (Sys.getEnv("LD_PRELOAD") ?? "").toLowerCase();
		if (Sys.getEnv("MANGOHUD") == "1" || preload.indexOf("mangohud") >= 0) result.push("MangoHud");
		if (Sys.getEnv("ENABLE_VKBASALT") == "1") result.push("vkBasalt");
		if (preload.indexOf("gameoverlayrenderer") >= 0) result.push("Steam");
		if (preload.indexOf("libgamemodeauto") >= 0) result.push("GameMode");
		if (preload.indexOf("obs_glcapture") >= 0 || preload.indexOf("libobs") >= 0) result.push("OBS");
		if (Sys.getEnv("ENABLE_GAMESCOPE_WSI") == "1") result.push("gamescope");
		#end
		return result;
	}

	/**
	 * What the user told the graphics driver to do with vertical sync, no matter what the game asks for:
	 * `true` for always on, `false` for always off and `null` for whatever the game wants.
	 */
	public static function forcedVsync():Null<Bool>
	{
		#if (sys && linux && !android)
		switch (Sys.getEnv("vblank_mode"))
		{
			case "0": return false;
			case "3": return true;
			default:
		}
		switch (Sys.getEnv("__GL_SYNC_TO_VBLANK"))
		{
			case "0": return false;
			case "1": return true;
			default:
		}
		#end
		return null;
	}
}
