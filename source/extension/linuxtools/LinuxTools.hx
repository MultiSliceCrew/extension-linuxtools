package extension.linuxtools;

class LinuxTools
{
	public static var supported(get, never):Bool;

	static function get_supported():Bool
	{
		#if (cpp && linux && !android)
		return true;
		#else
		return false;
		#end
	}

	#if (cpp && linux && !android)
	@:allow(extension.linuxtools)
	static inline function text(value:cpp.ConstCharStar):String
	{
		return value.toString();
	}

	@:allow(extension.linuxtools)
	static inline function native(value:Null<String>):cpp.ConstCharStar
	{
		return cpp.ConstCharStar.fromString(value == null ? "" : value);
	}
	#end
}
