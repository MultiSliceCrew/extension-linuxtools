package extension.linuxtools;

enum abstract AudioServer(String) to String
{
	var PIPEWIRE = "pipewire";
	var PULSEAUDIO = "pulseaudio";
	var JACK = "jack";
	var ALSA = "alsa";
	var NONE = "none";
}

class Audio
{
	public static function server():AudioServer
	{
		#if (sys && linux && !android)
		final runtime:Null<String> = Sys.getEnv("XDG_RUNTIME_DIR");
		if (runtime != null)
		{
			if (sys.FileSystem.exists(runtime + "/pipewire-0")) return PIPEWIRE;
			if (sys.FileSystem.exists(runtime + "/pulse/native")) return PULSEAUDIO;
		}
		if (Sys.getEnv("PULSE_SERVER") != null) return PULSEAUDIO;
		if (sys.FileSystem.exists("/dev/shm/jack_default_0") || Sys.getEnv("JACK_DEFAULT_SERVER") != null) return JACK;
		if (sys.FileSystem.exists("/proc/asound/cards")) return ALSA;
		return NONE;
		#else
		return NONE;
		#end
	}

	public static function soundCards():Array<String>
	{
		final cards:Array<String> = [];
		#if (sys && linux && !android)
		try
		{
			final text:String = sys.io.File.getContent("/proc/asound/cards");
			final pattern:EReg = ~/^\s*\d+\s+\[[^\]]*\]:\s*(.+)$/;
			for (line in text.split("\n"))
				if (pattern.match(line)) cards.push(StringTools.trim(pattern.matched(1)));
		}
		catch (e:Dynamic) {}
		#end
		return cards;
	}

	public static function suggestedBufferMs():Int
	{
		return switch (server())
		{
			case PIPEWIRE: 20;
			case JACK: 10;
			case PULSEAUDIO: 40;
			default: 50;
		}
	}
}
